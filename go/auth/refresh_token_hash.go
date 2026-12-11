//ff:func feature=auth type=util control=sequence
//ff:what refreshTokenHash — refresh token 의 sha256 hex 다이제스트 (HashRefreshToken·RefreshToken·RefreshRotate 공용)
package auth

import (
	"crypto/sha256"
	"encoding/hex"
)

// refreshTokenHash returns the sha256 hex digest (64 lowercase hex
// characters) of a refresh-token string. It is the value the caller stores
// through its model instead of the plaintext token.
func refreshTokenHash(token string) string {
	sum := sha256.Sum256([]byte(token))
	return hex.EncodeToString(sum[:])
}
