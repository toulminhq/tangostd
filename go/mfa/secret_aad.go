//ff:func feature=mfa type=util control=sequence
//ff:what secretAAD — TOTP 비밀 암호문의 AAD "<domain>-totp-secret:<user-id>" (다른 사용자 행으로 옮기면 풀리지 않는다)
package mfa

import "strconv"

// secretAAD binds an encrypted secret to its user: a ciphertext moved to
// another user's row does not decrypt.
func secretAAD(domain string, userID int64) []byte {
	return []byte(domain + "-totp-secret:" + strconv.FormatInt(userID, 10))
}
