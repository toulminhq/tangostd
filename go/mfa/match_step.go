//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what matchStep — 현재 칸의 앞뒤 한 칸 안에서 lastUsed 보다 큰 칸 중 코드가 맞는 칸을 찾는다 (없으면 -1)
package mfa

import "crypto/subtle"

// matchStep checks steps cur-1..cur+1, skipping any step at or below
// lastUsed (replay), and compares in constant time. It returns the last
// matching step, or -1 when none matches.
func matchStep(key []byte, code string, cur, lastUsed int64) int64 {
	var matched int64 = -1
	for step := cur - 1; step <= cur+1; step++ {
		if step <= lastUsed {
			continue
		}
		if subtle.ConstantTimeCompare([]byte(totpCode(key, step)), []byte(code)) == 1 {
			matched = step
		}
	}
	return matched
}
