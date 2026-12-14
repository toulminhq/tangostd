//ff:func feature=crypto type=util control=sequence
//ff:what Decrypt — do: base64(nonce||sealed) AES-256-GCM 암호문을 복호화해 plaintext로 쓴다
package crypto

import (
	"crypto/aes"
	"crypto/cipher"
	"encoding/base64"
	"encoding/hex"
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func decrypt
// @description AES-256-GCM 암호문을 복호화한다
//
// Decrypt reads ciphertext (the base64(nonce || sealed) form Encrypt writes)
// and key (32-byte hex) and writes plaintext. It fails on a base64 or hex
// decode error, a bad key size, "ciphertext too short", or a GCM
// authentication failure (tampering or a wrong key).
func Decrypt(ctx toulmin.Context, backing toulmin.Backing) error {
	ciphertext, err := toulmin.Arg[string](ctx, backing, "ciphertext")
	if err != nil {
		return err
	}
	key, err := toulmin.Arg[string](ctx, backing, "key")
	if err != nil {
		return err
	}
	data, err := base64.StdEncoding.DecodeString(ciphertext)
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
	nonceSize := gcm.NonceSize()
	if len(data) < nonceSize {
		return fmt.Errorf("ciphertext too short")
	}
	plaintext, err := gcm.Open(nil, data[:nonceSize], data[nonceSize:], nil)
	if err != nil {
		return err
	}
	return backing.Set(ctx, "plaintext", string(plaintext))
}
