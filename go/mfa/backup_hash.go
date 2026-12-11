//ff:func feature=mfa type=util control=sequence
//ff:what backupHash — 정규화한 백업 코드의 HMAC-SHA256("<user-id>:<code>") hex
package mfa

import (
	"crypto/hmac"
	"crypto/sha256"
	"encoding/hex"
	"strconv"
)

// backupHash binds a normalized backup code to its user.
func backupHash(key []byte, userID int64, normalized string) string {
	m := hmac.New(sha256.New, key)
	m.Write([]byte(strconv.FormatInt(userID, 10) + ":" + normalized))
	return hex.EncodeToString(m.Sum(nil))
}
