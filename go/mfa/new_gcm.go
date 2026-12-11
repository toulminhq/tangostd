//ff:func feature=mfa type=util control=sequence
//ff:what newGCM — "totp-secret v1" 하위 키로 AES-256-GCM 을 만든다
package mfa

import (
	"crypto/aes"
	"crypto/cipher"
)

// newGCM builds AES-256-GCM over the "totp-secret v1" sub-key.
func newGCM(keyEnv, domain string) (cipher.AEAD, error) {
	k, err := subKey(keyEnv, domain, "totp-secret v1")
	if err != nil {
		return nil, err
	}
	// A 32-byte HMAC-SHA256 sum is always a valid AES-256 key, and an AES
	// block is always 16 bytes, so neither constructor can fail here.
	block, _ := aes.NewCipher(k)
	return cipher.NewGCM(block)
}
