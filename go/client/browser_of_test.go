//ff:func feature=client type=util control=iteration dimension=1
//ff:what TestBrowserOf — 표본 User-Agent 마다 기대한 브라우저를 낸다
package client

import "testing"

func TestBrowserOf(t *testing.T) {
	for _, c := range uaSamples {
		if got := browserOf(c.ua); got != c.browser {
			t.Errorf("%q: got %q want %q", c.ua, got, c.browser)
		}
	}
}
