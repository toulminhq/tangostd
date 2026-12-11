//ff:func feature=google type=util control=iteration dimension=1
//ff:what isJWTShape — ID 토큰이 JWT 모양(4096자 이하, base64url 세 덩어리)인지
package google

import "strings"

// isJWTShape reports whether token is 1..4096 bytes of three dot-separated
// base64url parts. Anything else is rejected before calling Google.
func isJWTShape(token string) bool {
	if len(token) == 0 || len(token) > maxTokenLen || strings.Count(token, ".") != 2 {
		return false
	}
	for _, part := range strings.Split(token, ".") {
		if !isBase64URLPart(part) {
			return false
		}
	}
	return true
}
