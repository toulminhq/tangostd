//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestIsRedirectStatus — 301·302·303·307·308 만 참
package response

import "testing"

func TestIsRedirectStatus(t *testing.T) {
	for s, want := range map[int64]bool{301: true, 302: true, 303: true, 307: true, 308: true, 300: false, 304: false, 200: false} {
		if isRedirectStatus(s) != want {
			t.Errorf("%d: want %v", s, want)
		}
	}
}
