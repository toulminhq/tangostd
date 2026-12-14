//ff:func feature=auth type=util control=sequence
//ff:what TestRefreshToken — RefreshTTL 로 리프레시 토큰·만료 시각·해시를 내고, 설정·출력 오류는 멈춘다
package auth

import (
	"encoding/json"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestRefreshToken(t *testing.T) {
	useJWTConfig(t)
	ctx := toulmin.NewContext()
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "claims", Value: map[string]any{"user_id": int64(7)}},
		toulmin.OutSpec{Name: "refresh-token", Path: []string{"r"}},
		toulmin.OutSpec{Name: "expires-at", Path: []string{"r-exp"}},
		toulmin.OutSpec{Name: "hash", Path: []string{"r-hash"}},
	}
	if err := RefreshToken(ctx, backing); err != nil {
		t.Fatalf("RefreshToken: %v", err)
	}
	tok, _ := ctx.Get("r")
	exp, _ := ctx.Get("r-exp")
	if h, _ := ctx.Get("r-hash"); h != refreshTokenHash(tok.(string)) {
		t.Fatalf("hash must be sha256 hex of the token: %v", h)
	}
	if e, ok := exp.(time.Time); !ok || e.Before(time.Now().Add(59*time.Minute)) {
		t.Fatalf("expires-at must be about now+1h: %v", exp)
	}
	claims, err := parseToken(tok.(string))
	if err != nil || claims["user_id"] != json.Number("7") {
		t.Fatalf("parse: %v, %v", claims, err)
	}

	if err := RefreshToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "refresh-token"}}); err == nil {
		t.Fatal("expected refresh-token output error")
	}
	if err := RefreshToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "expires-at"}}); err == nil {
		t.Fatal("expected expires-at output error")
	}
	if err := RefreshToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "hash"}}); err == nil {
		t.Fatal("expected hash output error")
	}
	Configure(Config{SecretEnv: "JWT_SECRET", AccessTTL: time.Minute})
	if err := RefreshToken(ctx, toulmin.Backing{}); err == nil || err.Error() != "auth: RefreshTTL not configured" {
		t.Fatalf("RefreshTTL: %v", err)
	}
}
