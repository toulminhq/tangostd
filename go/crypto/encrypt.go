//ff:func feature=crypto type=util control=sequence
//ff:what Encrypt — do: 평문을 AES-256-GCM으로 암호화해 base64(nonce||sealed)를 ciphertext로 쓴다
package crypto

import (
	"crypto/aes"
	"crypto/cipher"
	"crypto/rand"
	"encoding/base64"
	"encoding/hex"
	"io"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func encrypt
// @description 평문을 AES-256-GCM으로 암호화한다
//
// Encrypt reads plaintext and key (32-byte key, hex, 64 chars) and writes
// ciphertext = base64(nonce || sealed). The GCM nonce is drawn from
// crypto/rand on every call. It fails on a bad hex key, a key that is not an
// AES key size, or a nonce read failure.
func Encrypt(ctx toulmin.Context, backing toulmin.Backing) error {
	plaintext, err := toulmin.Arg[string](ctx, backing, "plaintext")
	if err != nil {
		return err
	}
	key, err := toulmin.Arg[string](ctx, backing, "key")
	if err != nil {
		return err
	}
	keyBytes, err := hex.DecodeString(key)
	if err != nil {
		return err
	}
	block, err := aes.NewCipher(keyBytes)
	if err != nil {
		return err
	}
	// NewGCM fails only for a non-16-byte block size; an AES block is always 16.
	gcm, _ := cipher.NewGCM(block)
	nonce := make([]byte, gcm.NonceSize())
	if _, err := io.ReadFull(rand.Reader, nonce); err != nil {
		return err
	}
	sealed := gcm.Seal(nonce, nonce, []byte(plaintext), nil)
	return backing.Set(ctx, "ciphertext", base64.StdEncoding.EncodeToString(sealed))
}
