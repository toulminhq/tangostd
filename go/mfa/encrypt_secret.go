//ff:func feature=mfa type=util control=sequence
//ff:what encryptSecret — TOTP 비밀을 "v1:" + base64(nonce || 암호문+태그)로 암호화한다 (AAD = 사용자)
package mfa

import (
	"crypto/rand"
	"encoding/base64"
)

// encryptSecret seals raw with a fresh random nonce and the user's AAD and
// returns "v1:" + base64(nonce || ciphertext+tag).
func encryptSecret(keyEnv, domain string, userID int64, raw []byte) (string, error) {
	gcm, err := newGCM(keyEnv, domain)
	if err != nil {
		return "", err
	}
	nonce := make([]byte, gcm.NonceSize())
	_, _ = rand.Read(nonce) // never fails since Go 1.24
	sealed := gcm.Seal(nonce, nonce, raw, secretAAD(domain, userID))
	return encPrefix + base64.StdEncoding.EncodeToString(sealed), nil
}
