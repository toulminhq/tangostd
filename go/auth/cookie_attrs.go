//ff:type feature=auth type=model
//ff:what CookieAttrs — 인증 쿠키 발급 속성 (AccessName / RefreshName / SameSite / TTL)
package auth

import (
	"net/http"
	"time"
)

// CookieAttrs bundles the session-cookie parameters applied when the backend
// runs in `cookie` or `hybrid` auth mode. It is injected through
// Config.CookieAttrs on Configure(); SetAuthCookies / ClearAuthCookies read
// the current snapshot on every call so tests can mutate attrs via Configure
// without lifetime-managed state.
//
// Defaults (filled by resolvedCookieAttrs when a field is zero-valued):
//   - AccessName:  "__Host-access_token"
//   - RefreshName: "__Secure-refresh_token"
//   - SameSite:    http.SameSiteLaxMode
//   - AccessTTL / RefreshTTL: fall back to Config.AccessTTL / RefreshTTL.
//
// The `__Host-` prefix is intentional — it forces the browser to reject the
// cookie unless Secure=true, Path=/ (for access), and Domain is absent. This
// turns operator mis-configuration (HTTP dev URL, Domain typo) into a
// browser-level failure instead of a silent security downgrade. The refresh
// cookie uses `__Secure-` instead: it is scoped to Path=/auth/refresh, and
// browsers reject a `__Host-` cookie whose Path is not "/".
type CookieAttrs struct {
	// AccessName is the Set-Cookie name for the access token. Default
	// "__Host-access_token". Callers may override, but names that don't
	// start with "__Host-" lose the prefix-level browser enforcement.
	AccessName string
	// RefreshName is the Set-Cookie name for the refresh token. Default
	// "__Secure-refresh_token" (a `__Host-` name would be rejected by the
	// browser because the refresh cookie's Path is /auth/refresh).
	RefreshName string
	// SameSite controls the Set-Cookie SameSite attribute. Default Lax
	// (safe for top-level navigation, blocks cross-site POST). Strict
	// breaks cross-site navigation logins; None requires Secure and
	// weakens CSRF protection (use only for cross-origin SPA).
	SameSite http.SameSite
	// AccessTTL overrides the Max-Age of the access cookie. Zero means
	// "fall back to Config.AccessTTL".
	AccessTTL time.Duration
	// RefreshTTL overrides the Max-Age of the refresh cookie. Zero means
	// "fall back to Config.RefreshTTL".
	RefreshTTL time.Duration
}
