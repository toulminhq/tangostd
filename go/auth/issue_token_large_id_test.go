//ff:func feature=auth type=util control=sequence
//ff:what TestIssueTokenLargeID — 2^53 넘는 정수 ID 가 IssueToken → VerifyToken 왕복에서 int64 로 정확히 보존된다
package auth

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIssueTokenLargeID(t *testing.T) {
	useJWTConfig(t)
	const id = int64(9007199254740993) // 2^53 + 1: float64 would round it to ...992
	ctx := toulmin.NewContext()
	ctx.Set("user", map[string]any{"user_id": id, "nested": map[string]any{"ids": []any{id}}})
	if err := IssueToken(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "claims", Path: []string{"user"}},
		toulmin.OutSpec{Name: "access-token", Path: []string{"tok"}},
	}); err != nil {
		t.Fatal(err)
	}
	tok, _ := ctx.Get("tok")
	if err := VerifyToken(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "token", Value: tok},
		toulmin.OutSpec{Name: "claims", Path: []string{"claims"}},
	}); err != nil {
		t.Fatal(err)
	}
	v, _ := ctx.Get("claims")
	claims := v.(map[string]any)
	ids := claims["nested"].(map[string]any)["ids"].([]any)
	if claims["user_id"] != id || ids[0] != id {
		t.Fatalf("lost precision: %#v", claims)
	}
}
