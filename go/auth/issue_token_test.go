//ff:func feature=auth type=util control=sequence
//ff:what TestIssueToken — claims 를 담은 액세스 토큰과 만료 시각을 내고, 설정·출력 오류는 멈춘다
package auth

import (
	"encoding/json"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIssueToken(t *testing.T) {
	useJWTConfig(t)
	ctx := toulmin.NewContext()
	src := sampleClaim{UserID: 1, Email: "a@b.c", Role: "admin", OrgID: 42}
	ctx.Set("user", src)
	outs := toulmin.Backing{
		toulmin.InSpec{Name: "claims", Path: []string{"user"}},
		toulmin.OutSpec{Name: "access-token", Path: []string{"access"}},
		toulmin.OutSpec{Name: "expires-at", Path: []string{"exp"}},
	}
	if err := IssueToken(ctx, outs); err != nil {
		t.Fatalf("IssueToken: %v", err)
	}
	tok, _ := ctx.Get("access")
	exp, _ := ctx.Get("exp")
	if e, ok := exp.(time.Time); !ok || !e.After(time.Now()) || e.After(time.Now().Add(time.Minute)) {
		t.Fatalf("expires-at: %v", exp)
	}
	claims, err := parseToken(tok.(string))
	if err != nil {
		t.Fatalf("parse: %v", err)
	}
	delete(claims, "exp")
	raw, _ := json.Marshal(claims)
	var got sampleClaim
	if err := json.Unmarshal(raw, &got); err != nil || got != src {
		t.Fatalf("claims round-trip: %+v, %v", got, err)
	}

	if err := IssueToken(ctx, toulmin.Backing{}); err != nil {
		t.Fatalf("no claims, no outputs: %v", err)
	}
	if err := IssueToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "access-token"}}); err == nil {
		t.Fatal("expected access-token output error")
	}
	if err := IssueToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "expires-at"}}); err == nil {
		t.Fatal("expected expires-at output error")
	}
	Configure(Config{SecretEnv: "JWT_SECRET"})
	if err := IssueToken(ctx, toulmin.Backing{}); err == nil || err.Error() != "auth: AccessTTL not configured" {
		t.Fatalf("AccessTTL: %v", err)
	}
}
