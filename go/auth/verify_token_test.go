//ff:func feature=auth type=util control=sequence
//ff:what TestVerifyToken — 유효한 토큰의 claims 를 map[string]any 로 내고, 입력 누락·무효 토큰·출력 실패는 오류
package auth

import (
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestVerifyToken(t *testing.T) {
	useJWTConfig(t)
	tok, _, err := signToken(currentConfig(), time.Minute, "AccessTTL", sampleClaim{UserID: 9, Role: "user"})
	if err != nil {
		t.Fatal(err)
	}
	ctx := toulmin.NewContext()
	in := toulmin.InSpec{Name: "token", Value: tok}
	if err := VerifyToken(ctx, toulmin.Backing{in, toulmin.OutSpec{Name: "claims", Path: []string{"me"}}}); err != nil {
		t.Fatalf("VerifyToken: %v", err)
	}
	v, _ := ctx.Get("me")
	claims, ok := v.(map[string]any)
	if !ok || claims["user_id"] != int64(9) || claims["role"] != "user" {
		t.Fatalf("claims: %#v", v)
	}

	if err := VerifyToken(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("expected missing-input error")
	}
	if err := VerifyToken(ctx, toulmin.Backing{toulmin.InSpec{Name: "token", Value: "garbage.not.jwt"}}); err == nil {
		t.Fatal("expected invalid-token error")
	}
	if err := VerifyToken(ctx, toulmin.Backing{in, toulmin.OutSpec{Name: "claims"}}); err == nil {
		t.Fatal("expected output error")
	}
}
