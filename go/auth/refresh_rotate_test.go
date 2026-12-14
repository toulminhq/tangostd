//ff:func feature=auth type=util control=iteration dimension=1
//ff:what TestRefreshRotate — 같은 claims 로 새 토큰을 서명해 claims·해시와 함께 내고, 검증·서명·출력 실패는 멈춘다
package auth

import (
	"encoding/json"
	"strings"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestRefreshRotate(t *testing.T) {
	useJWTConfig(t)
	ctx := toulmin.NewContext()
	claims := map[string]any{"user_id": int64(9007199254740993), "role": "admin", "org_id": 42}
	in := func(tok string) toulmin.InSpec { return toulmin.InSpec{Name: "refresh-token", Value: tok} }
	outs := []toulmin.Spec{
		toulmin.OutSpec{Name: "claims", Path: []string{"claims"}},
		toulmin.OutSpec{Name: "old-hash", Path: []string{"old"}},
		toulmin.OutSpec{Name: "access-token", Path: []string{"access"}},
		toulmin.OutSpec{Name: "refresh-token", Path: []string{"refresh"}},
		toulmin.OutSpec{Name: "refresh-hash", Path: []string{"refresh-hash"}},
		toulmin.OutSpec{Name: "expires-at", Path: []string{"exp"}},
	}
	tok, _, err := signToken(currentConfig(), 2*time.Hour, "RefreshTTL", claims)
	if err != nil {
		t.Fatal(err)
	}

	if err := RefreshRotate(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("expected missing-input error")
	}
	if err := RefreshRotate(ctx, toulmin.Backing{in("garbage.not.jwt")}); err == nil || !strings.HasPrefix(err.Error(), "auth: verify refresh token:") {
		t.Fatalf("invalid JWT: %v", err)
	}
	access0, _, _ := signToken(currentConfig(), time.Minute, "AccessTTL", claims)
	if err := RefreshRotate(ctx, toulmin.Backing{in(access0)}); err == nil || err.Error() != "auth: access token used as refresh token" {
		t.Fatalf("access token as refresh: %v", err)
	}

	// Happy path: same claims re-signed, hashes of the old and new tokens.
	if err := RefreshRotate(ctx, append(toulmin.Backing{in(tok)}, outs...)); err != nil {
		t.Fatalf("RefreshRotate: %v", err)
	}
	got := map[string]any{}
	for _, k := range []string{"claims", "old", "access", "refresh", "refresh-hash", "exp"} {
		got[k], _ = ctx.Get(k)
	}
	c := got["claims"].(map[string]any)
	if len(c) != 3 || c["user_id"] != int64(9007199254740993) || c["org_id"] != int64(42) || c["role"] != "admin" {
		t.Fatalf("claims (exp/jti/typ dropped, numbers as VerifyToken): %v", c)
	}
	if got["old"] != refreshTokenHash(tok) {
		t.Fatalf("old-hash: %v", got["old"])
	}
	newRefresh := got["refresh"].(string)
	if newRefresh == tok || got["refresh-hash"] != refreshTokenHash(newRefresh) {
		t.Fatalf("refresh-hash: %v", got["refresh-hash"])
	}
	if e, ok := got["exp"].(time.Time); !ok || e.Before(time.Now().Add(59*time.Minute)) {
		t.Fatalf("expires-at must be about now+1h: %v", got["exp"])
	}
	a, err := parseToken(got["access"].(string))
	if err != nil || a["user_id"] != json.Number("9007199254740993") || a["typ"] != nil {
		t.Fatalf("new access claims: %v, %v", a, err)
	}
	r, err := parseToken(newRefresh)
	if err != nil || r["org_id"] != json.Number("42") || r["typ"] != refreshTyp {
		t.Fatalf("new refresh claims: %v, %v", r, err)
	}

	// Output failures, one per output.
	for i := range outs {
		bad := append(toulmin.Backing{}, outs...)
		bad[i] = toulmin.OutSpec{Name: outs[i].(toulmin.OutSpec).Name}
		if err := RefreshRotate(ctx, append(toulmin.Backing{in(tok)}, bad...)); err == nil {
			t.Errorf("expected output error for %s", outs[i].(toulmin.OutSpec).Name)
		}
	}

	// Signing failures: a TTL removed after the token was issued.
	Configure(Config{SecretEnv: "JWT_SECRET", RefreshTTL: time.Hour})
	if err := RefreshRotate(ctx, toulmin.Backing{in(tok)}); err == nil || !strings.HasPrefix(err.Error(), "auth: issue access token:") {
		t.Fatalf("access signing: %v", err)
	}
	Configure(Config{SecretEnv: "JWT_SECRET", AccessTTL: time.Minute})
	if err := RefreshRotate(ctx, toulmin.Backing{in(tok)}); err == nil || !strings.HasPrefix(err.Error(), "auth: issue refresh token:") {
		t.Fatalf("refresh signing: %v", err)
	}
}
