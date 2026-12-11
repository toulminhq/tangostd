//ff:func feature=auth type=util control=sequence
//ff:what SetAuthCookies — __Host- prefix + HttpOnly + Secure + SameSite 로 access/refresh 쿠키 발급
package auth

import "github.com/gin-gonic/gin"

// refreshCookiePath is the Path attribute of the refresh cookie. Scoping it
// to /auth/refresh means the browser only sends the refresh token to that
// single endpoint, reducing the XSS blast radius compared to a site-wide
// refresh cookie.
const refreshCookiePath = "/auth/refresh"

// SetAuthCookies writes the `__Host-access_token` + `__Secure-refresh_token`
// Set-Cookie headers. Behaviour:
//
//   - Mode == "bearer" (or empty) → no-op. Bearer-only deployments never
//     leak cookies; this lets the generated handler unconditionally invoke
//     SetAuthCookies without branching.
//   - HttpOnly = true (always) — JS cannot read or overwrite the cookie.
//   - Secure = true (always) — `__Host-` / `__Secure-` prefixes would
//     otherwise be browser-rejected.
//   - SameSite from CookieAttrs.SameSite (default Lax).
//   - Access cookie: Path = "/" (required by `__Host-` prefix).
//   - Refresh cookie: Path = "/auth/refresh" (scoped — see constant above),
//     hence the `__Secure-` prefix: `__Host-` demands Path = "/".
//   - Domain = "" (host-only; `__Host-` prefix rejects cookies with Domain).
//
// maxAge derives from CookieAttrs.AccessTTL / RefreshTTL (or
// Config.AccessTTL / RefreshTTL as fallback). maxAge <= 0 produces a session
// cookie, which defeats the refresh flow — callers should ensure TTLs are set
// via Configure.
func SetAuthCookies(c *gin.Context, access, refresh string) {
	cfg := currentConfig()
	if cfg.Mode == "bearer" || cfg.Mode == "" {
		return
	}
	attrs := resolvedCookieAttrs(cfg)

	accessMaxAge := int(attrs.AccessTTL.Seconds())
	refreshMaxAge := int(attrs.RefreshTTL.Seconds())

	// Gin's SetCookie copies c.sameSite into each emission, so SetSameSite
	// must be called immediately before SetCookie.
	c.SetSameSite(attrs.SameSite)
	c.SetCookie(attrs.AccessName, access, accessMaxAge, "/", "", true, true)

	c.SetSameSite(attrs.SameSite)
	c.SetCookie(attrs.RefreshName, refresh, refreshMaxAge, refreshCookiePath, "", true, true)
}
