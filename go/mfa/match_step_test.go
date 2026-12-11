//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestMatchStep — cur±1 안의 맞는 단계를 돌려주고, lastUsed 이하는 건너뛰며, 없으면 -1
package mfa

import "testing"

// TestMatchStep covers matchStep: a match in the window, a step skipped as
// replayed, a code outside the window, and a wrong code.
func TestMatchStep(t *testing.T) {
	key := []byte("12345678901234567890")
	cases := []struct {
		name          string
		code          string
		cur, lastUsed int64
		want          int64
	}{
		{"current step", totpCode(key, 100), 100, 0, 100},
		{"previous step", totpCode(key, 99), 100, 0, 99},
		{"next step", totpCode(key, 101), 100, 0, 101},
		{"replayed step", totpCode(key, 99), 100, 99, -1},
		{"outside window", totpCode(key, 97), 100, 0, -1},
		{"wrong code", "abcdef", 100, 0, -1},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := matchStep(key, c.code, c.cur, c.lastUsed); got != c.want {
				t.Errorf("matchStep = %d, want %d", got, c.want)
			}
		})
	}
}
