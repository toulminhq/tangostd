//ff:func feature=auth type=util control=sequence
//ff:what TestResolvedCookieAttrs — 빈 필드는 기본값으로 채우고 지정한 값은 그대로 둔다
package auth

import (
	"net/http"
	"testing"
	"time"
)

func TestResolvedCookieAttrs(t *testing.T) {
	a := resolvedCookieAttrs(Config{AccessTTL: 5 * time.Minute, RefreshTTL: time.Hour})
	want := CookieAttrs{
		AccessName:  "__Host-access_token",
		RefreshName: "__Secure-refresh_token",
		SameSite:    http.SameSiteLaxMode,
		AccessTTL:   5 * time.Minute,
		RefreshTTL:  time.Hour,
	}
	if a != want {
		t.Fatalf("defaults: got %+v, want %+v", a, want)
	}
	set := CookieAttrs{AccessName: "a", RefreshName: "r", SameSite: http.SameSiteStrictMode, AccessTTL: time.Second, RefreshTTL: 2 * time.Second}
	if got := resolvedCookieAttrs(Config{AccessTTL: time.Hour, RefreshTTL: time.Hour, CookieAttrs: set}); got != set {
		t.Fatalf("overrides: got %+v, want %+v", got, set)
	}
}
