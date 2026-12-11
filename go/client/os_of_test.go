//ff:func feature=client type=util control=iteration dimension=1
//ff:what TestOsOf — 표본 User-Agent 마다 기대한 OS 를 낸다
package client

import "testing"

func TestOsOf(t *testing.T) {
	for _, c := range uaSamples {
		if got := osOf(c.ua); got != c.os {
			t.Errorf("%q: got %q want %q", c.ua, got, c.os)
		}
	}
}
