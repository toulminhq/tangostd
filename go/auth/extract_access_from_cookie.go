//ff:func feature=auth type=util control=sequence
//ff:what ExtractAccessFromCookie — 요청 쿠키에서 access token 을 꺼낸다 (없으면 "")
package auth

import "github.com/gin-gonic/gin"

// ExtractAccessFromCookie returns the access-token value from the request's
// cookie jar, or "" when the cookie is absent. The cookie name respects
// CookieAttrs.AccessName so overrides in Configure propagate through the
// generated middleware.
//
// Errors from gin's Cookie() (practically only ErrNoCookie) collapse to an
// empty string — the caller treats "" as unauthenticated without leaking
// the underlying error.
func ExtractAccessFromCookie(c *gin.Context) string {
	attrs := resolvedCookieAttrs(currentConfig())
	v, err := c.Cookie(attrs.AccessName)
	if err != nil {
		return ""
	}
	return v
}
