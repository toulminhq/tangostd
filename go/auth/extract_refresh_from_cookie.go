//ff:func feature=auth type=util control=sequence
//ff:what ExtractRefreshFromCookie — 요청 쿠키에서 refresh token 을 꺼낸다 (없으면 "")
package auth

import "github.com/gin-gonic/gin"

// ExtractRefreshFromCookie mirrors ExtractAccessFromCookie for the refresh
// token. Only the /auth/refresh handler should call this — any other path
// will not see the cookie because the refresh cookie is issued with
// Path=/auth/refresh.
func ExtractRefreshFromCookie(c *gin.Context) string {
	attrs := resolvedCookieAttrs(currentConfig())
	v, err := c.Cookie(attrs.RefreshName)
	if err != nil {
		return ""
	}
	return v
}
