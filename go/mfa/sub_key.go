//ff:func feature=mfa type=util control=sequence
//ff:what subKey — 마스터 키에서 용도별 하위 키를 HMAC-SHA256("<domain> mfa <purpose>")으로 가른다
package mfa

import (
	"crypto/hmac"
	"crypto/sha256"
)

// subKey derives a per-purpose key: HMAC-SHA256(master, domain + " mfa " +
// purpose). Purposes are "totp-secret v1" (secret encryption) and
// "backup-code v1" (backup code hashes).
func subKey(keyEnv, domain, purpose string) ([]byte, error) {
	k, err := masterKey(keyEnv)
	if err != nil {
		return nil, err
	}
	m := hmac.New(sha256.New, k)
	m.Write([]byte(domain + " mfa " + purpose))
	return m.Sum(nil), nil
}
