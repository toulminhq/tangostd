//ff:func feature=crypto type=util control=iteration dimension=1
//ff:what TestDecrypt — decodes a known ciphertext; input, decode, size and tamper errors are returned
package crypto

import (
	"crypto/aes"
	"crypto/cipher"
	"encoding/base64"
	"encoding/hex"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDecrypt(t *testing.T) {
	const key = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
	kb, _ := hex.DecodeString(key)
	block, _ := aes.NewCipher(kb)
	gcm, _ := cipher.NewGCM(block)
	nonce := make([]byte, gcm.NonceSize())
	good := base64.StdEncoding.EncodeToString(gcm.Seal(nonce, nonce, []byte("secret"), nil))
	ctx := toulmin.NewContext()
	err := Decrypt(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "ciphertext", Value: good},
		toulmin.InSpec{Name: "key", Value: key},
		toulmin.OutSpec{Name: "plaintext", Path: []string{"p"}},
	})
	if p, _ := ctx.Get("p"); err != nil || p != "secret" {
		t.Fatalf("decrypt: %v %v", err, p)
	}
	short := base64.StdEncoding.EncodeToString([]byte("abc"))
	tampered := base64.StdEncoding.EncodeToString(append(gcm.Seal(nonce, nonce, []byte("secret"), nil), 0))
	cases := [][2]any{
		{nil, key},
		{good, nil},
		{"!!!", key},
		{good, "zz"},
		{good, "0011"},
		{short, key},
		{tampered, key},
	}
	for i, c := range cases {
		var s toulmin.Backing
		if c[0] != nil {
			s = append(s, toulmin.InSpec{Name: "ciphertext", Value: c[0]})
		}
		if c[1] != nil {
			s = append(s, toulmin.InSpec{Name: "key", Value: c[1]})
		}
		if err := Decrypt(ctx, s); err == nil {
			t.Fatalf("case %d: want error", i)
		}
	}
}
