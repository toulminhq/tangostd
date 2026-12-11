//ff:func feature=auth type=util control=sequence
//ff:what resolvedCookieAttrs — CookieAttrs 의 빈 필드를 기본값으로 채운다
package auth

import "net/http"

// resolvedCookieAttrs fills zero-valued fields with defaults. Internal
// helper shared by SetAuthCookies / ClearAuthCookies / Extract*FromCookie
// so every caller sees the same name even when Configure was never called.
func resolvedCookieAttrs(cfg Config) CookieAttrs {
	a := cfg.CookieAttrs
	if a.AccessName == "" {
		a.AccessName = "__Host-access_token"
	}
	if a.RefreshName == "" {
		a.RefreshName = "__Secure-refresh_token"
	}
	if a.SameSite == 0 {
		a.SameSite = http.SameSiteLaxMode
	}
	if a.AccessTTL == 0 {
		a.AccessTTL = cfg.AccessTTL
	}
	if a.RefreshTTL == 0 {
		a.RefreshTTL = cfg.RefreshTTL
	}
	return a
}
