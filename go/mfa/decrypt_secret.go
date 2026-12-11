//ff:func feature=mfa type=util control=sequence
//ff:what decryptSecret — encryptSecret 의 암호문을 푼다 (접두사·길이·키·사용자가 틀리면 오류)
package mfa

import (
	"encoding/base64"
	"errors"
	"strings"
)

// decryptSecret opens a "v1:" ciphertext for userID. An unknown prefix, bad
// base64, a missing or wrong key, a ciphertext shorter than the nonce, or a
// ciphertext bound to another user is an error.
func decryptSecret(keyEnv, domain string, userID int64, enc string) ([]byte, error) {
	if !strings.HasPrefix(enc, encPrefix) {
		return nil, errors.New("mfa: unknown totp secret format")
	}
	data, err := base64.StdEncoding.DecodeString(strings.TrimPrefix(enc, encPrefix))
	if err != nil {
		return nil, err
	}
	gcm, err := newGCM(keyEnv, domain)
	if err != nil {
		return nil, err
	}
	if len(data) < gcm.NonceSize() {
		return nil, errors.New("mfa: totp secret too short")
	}
	return gcm.Open(nil, data[:gcm.NonceSize()], data[gcm.NonceSize():], secretAAD(domain, userID))
}
