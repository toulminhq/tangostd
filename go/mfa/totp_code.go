//ff:func feature=mfa type=util control=sequence
//ff:what totpCode — 시간 칸 step 의 HOTP(RFC 4226, SHA-1) 값을 6자리로 만든다
package mfa

import (
	"crypto/hmac"
	"crypto/sha1"
	"encoding/binary"
	"fmt"
)

// totpCode is HOTP(key, step) truncated to totpDigits decimal digits.
func totpCode(key []byte, step int64) string {
	var msg [8]byte
	binary.BigEndian.PutUint64(msg[:], uint64(step))
	m := hmac.New(sha1.New, key)
	m.Write(msg[:])
	sum := m.Sum(nil)
	off := sum[len(sum)-1] & 0x0f
	bin := binary.BigEndian.Uint32(sum[off:off+4]) & 0x7fffffff
	return fmt.Sprintf("%06d", bin%1000000)
}
