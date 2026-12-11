//ff:func feature=auth type=util control=sequence
//ff:what TestExtractAccessFromCookie — access 쿠키 값을 꺼내고 없으면 "" (이름 재정의 반영)
package auth

import (
	"net/http"
	"testing"
)

func TestExtractAccessFromCookie(t *testing.T) {
	t.Cleanup(func() { Configure(Config{}) })
	Configure(Config{Mode: "cookie"})
	c, _ := newRecorderCtx(t)
	if got := ExtractAccessFromCookie(c); got != "" {
		t.Fatalf("absent cookie: got %q", got)
	}
	c.Request.AddCookie(&http.Cookie{Name: "__Host-access_token", Value: "hello"})
	if got := ExtractAccessFromCookie(c); got != "hello" {
		t.Fatalf("got %q, want hello", got)
	}
	Configure(Config{Mode: "cookie", CookieAttrs: CookieAttrs{AccessName: "acc"}})
	c, _ = newRecorderCtx(t)
	c.Request.AddCookie(&http.Cookie{Name: "acc", Value: "v"})
	if got := ExtractAccessFromCookie(c); got != "v" {
		t.Fatalf("override name: got %q", got)
	}
}
