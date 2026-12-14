//ff:func feature=auth type=util control=sequence
//ff:what TestHashPassword — bcrypt 해시를 hashed-password 로 내고, 입력 누락·72바이트 초과·출력 실패는 오류
package auth

import (
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"golang.org/x/crypto/bcrypt"
)

func TestHashPassword(t *testing.T) {
	ctx := toulmin.NewContext()
	out := toulmin.OutSpec{Name: "hashed-password", Path: []string{"h"}}
	if err := HashPassword(ctx, toulmin.Backing{toulmin.InSpec{Name: "password", Value: "s3cret"}, out}); err != nil {
		t.Fatalf("HashPassword: %v", err)
	}
	h, _ := ctx.Get("h")
	hash, _ := h.(string)
	if bcrypt.CompareHashAndPassword([]byte(hash), []byte("s3cret")) != nil {
		t.Fatalf("output %q is not a bcrypt hash of the password", hash)
	}
	if err := HashPassword(ctx, toulmin.Backing{out}); err == nil {
		t.Fatal("expected missing-input error")
	}
	long := toulmin.InSpec{Name: "password", Value: strings.Repeat("x", 73)}
	if err := HashPassword(ctx, toulmin.Backing{long, out}); err == nil {
		t.Fatal("expected bcrypt error for a password over 72 bytes")
	}
	badOut := toulmin.OutSpec{Name: "hashed-password"}
	if err := HashPassword(ctx, toulmin.Backing{toulmin.InSpec{Name: "password", Value: "p"}, badOut}); err == nil {
		t.Fatal("expected output error")
	}
}
