//ff:func feature=auth type=util control=iteration dimension=1
//ff:what TestSetAuthCookies — cookie 모드는 __Host- 쿠키 둘을 발급하고 bearer·빈 모드는 아무것도 안 한다
package auth

import (
	"net/http"
	"testing"
	"time"
)

func TestSetAuthCookies(t *testing.T) {
	t.Cleanup(func() { Configure(Config{}) })
	Configure(Config{AccessTTL: 15 * time.Minute, RefreshTTL: 168 * time.Hour, Mode: "cookie"})
	c, w := newRecorderCtx(t)
	SetAuthCookies(c, "access-jwt", "refresh-jwt")
	cookies := w.Result().Cookies()
	if len(cookies) != 2 {
		t.Fatalf("expected 2 cookies, got %+v", cookies)
	}
	access, refresh := cookies[0], cookies[1]
	if access.Name != "__Host-access_token" || access.Value != "access-jwt" || access.Path != "/" ||
		!access.HttpOnly || !access.Secure || access.Domain != "" || access.SameSite != http.SameSiteLaxMode ||
		access.MaxAge != int((15*time.Minute).Seconds()) {
		t.Errorf("access cookie: %+v", access)
	}
	if refresh.Name != "__Secure-refresh_token" || refresh.Value != "refresh-jwt" || refresh.Path != refreshCookiePath ||
		!refresh.HttpOnly || !refresh.Secure || refresh.MaxAge != int((168*time.Hour).Seconds()) {
		t.Errorf("refresh cookie: %+v", refresh)
	}

	for _, mode := range []string{"bearer", ""} {
		Configure(Config{AccessTTL: time.Minute, RefreshTTL: time.Hour, Mode: mode})
		c, w := newRecorderCtx(t)
		SetAuthCookies(c, "a", "r")
		if got := w.Header().Get("Set-Cookie"); got != "" {
			t.Errorf("mode %q must be a no-op, got %q", mode, got)
		}
	}
}
