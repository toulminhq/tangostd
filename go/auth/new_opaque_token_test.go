//ff:func feature=auth type=util control=sequence
//ff:what TestNewOpaqueToken — 64자 hex 토큰과 그 SHA-256 hex 를 내고 매번 다르며, 출력 실패는 오류
package auth

import (
	"crypto/sha256"
	"encoding/hex"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNewOpaqueToken(t *testing.T) {
	ctx := toulmin.NewContext()
	backing := toulmin.Backing{toulmin.OutSpec{Name: "token", Path: []string{"tok"}}, toulmin.OutSpec{Name: "hash", Path: []string{"h"}}}
	if err := NewOpaqueToken(ctx, backing); err != nil {
		t.Fatal(err)
	}
	tv, _ := ctx.Get("tok")
	hv, _ := ctx.Get("h")
	tok, _ := tv.(string)
	sum := sha256.Sum256([]byte(tok))
	if b, err := hex.DecodeString(tok); err != nil || len(b) != 32 || hv != hex.EncodeToString(sum[:]) {
		t.Fatalf("token %q hash %v", tok, hv)
	}
	_ = NewOpaqueToken(ctx, backing)
	if v, _ := ctx.Get("tok"); v == tok {
		t.Fatal("two tokens must differ")
	}
	if err := NewOpaqueToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "token"}}); err == nil {
		t.Fatal("expected token output error")
	}
	if err := NewOpaqueToken(ctx, toulmin.Backing{toulmin.OutSpec{Name: "hash"}}); err == nil {
		t.Fatal("expected hash output error")
	}
}
