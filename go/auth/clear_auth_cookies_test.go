//ff:func feature=auth type=util control=iteration dimension=1
//ff:what TestClearAuthCookies — cookie 모드는 발급 Path 그대로 Max-Age=0 삭제 쿠키 둘, bearer·빈 모드는 no-op
package auth

import (
	"strings"
	"testing"
	"time"
)

func TestClearAuthCookies(t *testing.T) {
	t.Cleanup(func() { Configure(Config{}) })
	Configure(Config{AccessTTL: 15 * time.Minute, RefreshTTL: 168 * time.Hour, Mode: "cookie"})
	c, w := newRecorderCtx(t)
	ClearAuthCookies(c)
	headers := w.Header().Values("Set-Cookie")
	if len(headers) != 2 {
		t.Fatalf("expected 2 Set-Cookie headers, got %v", headers)
	}
	if !strings.HasPrefix(headers[0], "__Host-access_token=;") || !strings.Contains(headers[0], "Path=/;") || !strings.Contains(headers[0], "Max-Age=0") {
		t.Errorf("access delete cookie: %q", headers[0])
	}
	if !strings.HasPrefix(headers[1], "__Secure-refresh_token=;") || !strings.Contains(headers[1], "Path=/auth/refresh") || !strings.Contains(headers[1], "Max-Age=0") {
		t.Errorf("refresh delete cookie: %q", headers[1])
	}

	for _, mode := range []string{"bearer", ""} {
		Configure(Config{Mode: mode})
		c, w := newRecorderCtx(t)
		ClearAuthCookies(c)
		if got := w.Header().Get("Set-Cookie"); got != "" {
			t.Errorf("mode %q must be a no-op, got %q", mode, got)
		}
	}
}
