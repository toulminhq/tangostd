//ff:func feature=auth type=util control=sequence
//ff:what TestHashRefreshToken — sha256 hex 를 hash 로 내고 (빈 문자열의 알려진 값), 입력 누락·출력 오류는 멈춘다
package auth

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHashRefreshToken(t *testing.T) {
	ctx := toulmin.NewContext()
	out := toulmin.OutSpec{Name: "hash", Path: []string{"h"}}
	if err := HashRefreshToken(ctx, toulmin.Backing{toulmin.InSpec{Name: "token", Value: ""}, out}); err != nil {
		t.Fatal(err)
	}
	if h, _ := ctx.Get("h"); h != "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" {
		t.Fatalf("sha256(\"\") = %v", h)
	}
	if err := HashRefreshToken(ctx, toulmin.Backing{toulmin.InSpec{Name: "token", Value: "a"}, out}); err != nil {
		t.Fatal(err)
	}
	if h, _ := ctx.Get("h"); h != refreshTokenHash("a") || h == refreshTokenHash("b") {
		t.Fatalf("hash(a) = %v", h)
	}
	if err := HashRefreshToken(ctx, toulmin.Backing{out}); err == nil {
		t.Fatal("expected missing-token error")
	}
	if err := HashRefreshToken(ctx, toulmin.Backing{toulmin.InSpec{Name: "token", Value: "a"}, toulmin.OutSpec{Name: "hash"}}); err == nil {
		t.Fatal("expected hash output error")
	}
}
