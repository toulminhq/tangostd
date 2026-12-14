//ff:func feature=crypto type=util control=sequence
//ff:what TestHashToken — SHA-256 hex 를 hash 로 내고, 입력 누락은 오류
package crypto

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHashToken(t *testing.T) {
	ctx := toulmin.NewContext()
	backing := toulmin.Backing{toulmin.InSpec{Name: "token", Value: "abc"}, toulmin.OutSpec{Name: "hash", Path: []string{"h"}}}
	if err := HashToken(ctx, backing); err != nil {
		t.Fatal(err)
	}
	const want = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
	if v, _ := ctx.Get("h"); v != want {
		t.Fatalf("got %v", v)
	}
	if err := HashToken(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("expected missing token error")
	}
}
