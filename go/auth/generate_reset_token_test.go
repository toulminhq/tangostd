//ff:func feature=auth type=util control=sequence
//ff:what TestGenerateResetToken — NewOpaqueToken 과 같이 64자 hex 토큰과 해시를 낸다
package auth

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestGenerateResetToken(t *testing.T) {
	ctx := toulmin.NewContext()
	backing := toulmin.Backing{toulmin.OutSpec{Name: "token", Path: []string{"tok"}}, toulmin.OutSpec{Name: "hash", Path: []string{"h"}}}
	if err := GenerateResetToken(ctx, backing); err != nil {
		t.Fatal(err)
	}
	tok, _ := ctx.Get("tok")
	h, _ := ctx.Get("h")
	if s, _ := tok.(string); len(s) != 64 || h == nil {
		t.Fatalf("token %v hash %v", tok, h)
	}
}
