//ff:func feature=client type=util control=iteration dimension=1
//ff:what TestDeviceOf — 표본 User-Agent 마다 기대한 기기 종류를 낸다
package client

import "testing"

func TestDeviceOf(t *testing.T) {
	for _, c := range uaSamples {
		if got := deviceOf(c.ua, c.os); got != c.device {
			t.Errorf("%q: got %q want %q", c.ua, got, c.device)
		}
	}
}
