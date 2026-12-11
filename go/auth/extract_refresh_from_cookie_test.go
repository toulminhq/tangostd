//ff:func feature=auth type=util control=sequence
//ff:what TestExtractRefreshFromCookie — refresh 쿠키 값을 꺼내고 없으면 ""
package auth

import (
	"net/http"
	"testing"
)

func TestExtractRefreshFromCookie(t *testing.T) {
	t.Cleanup(func() { Configure(Config{}) })
	Configure(Config{Mode: "cookie"})
	c, _ := newRecorderCtx(t)
	c.Request.AddCookie(&http.Cookie{Name: "__Host-access_token", Value: "a"})
	if got := ExtractRefreshFromCookie(c); got != "" {
		t.Fatalf("absent cookie: got %q", got)
	}
	c.Request.AddCookie(&http.Cookie{Name: "__Secure-refresh_token", Value: "r"})
	if got := ExtractRefreshFromCookie(c); got != "r" {
		t.Fatalf("got %q, want r", got)
	}
}
