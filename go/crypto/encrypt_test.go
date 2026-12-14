//ff:func feature=crypto type=util control=iteration dimension=1
//ff:what TestEncrypt — writes a ciphertext Decrypt reverses; input, key and nonce errors are returned
package crypto

import (
	"crypto/rand"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestEncrypt(t *testing.T) {
	const key = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
	ctx := toulmin.NewContext()
	err := Encrypt(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "plaintext", Value: "hello"},
		toulmin.InSpec{Name: "key", Value: key},
		toulmin.OutSpec{Name: "ciphertext", Path: []string{"c"}},
	})
	c, _ := ctx.Get("c")
	if err != nil || c == "" {
		t.Fatalf("encrypt: %v %v", err, c)
	}
	err = Decrypt(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "ciphertext", Path: []string{"c"}},
		toulmin.InSpec{Name: "key", Value: key},
		toulmin.OutSpec{Name: "plaintext", Path: []string{"p"}},
	})
	if p, _ := ctx.Get("p"); err != nil || p != "hello" {
		t.Fatalf("round trip: %v %v", err, p)
	}
	bad := []toulmin.Backing{
		{},
		{toulmin.InSpec{Name: "plaintext", Value: "x"}},
		{toulmin.InSpec{Name: "plaintext", Value: "x"}, toulmin.InSpec{Name: "key", Value: "zz"}},
		{toulmin.InSpec{Name: "plaintext", Value: "x"}, toulmin.InSpec{Name: "key", Value: "0011"}},
	}
	for i, s := range bad {
		if err := Encrypt(ctx, s); err == nil {
			t.Fatalf("case %d: want error", i)
		}
	}
	saved := rand.Reader
	rand.Reader = strings.NewReader("")
	err = Encrypt(ctx, toulmin.Backing{toulmin.InSpec{Name: "plaintext", Value: "x"}, toulmin.InSpec{Name: "key", Value: key}})
	rand.Reader = saved
	if err == nil {
		t.Fatal("nonce read failure: want error")
	}
}
