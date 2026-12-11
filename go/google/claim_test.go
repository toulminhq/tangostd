//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestClaim — 문자열 claim은 그대로, 없거나 문자열이 아니거나 맵이 nil이면 ""
package google

import "testing"

// TestClaim covers claim on a string, a missing key, a non-string value and
// a nil map.
func TestClaim(t *testing.T) {
	m := map[string]any{"sub": "123", "exp": int64(9)}
	cases := []struct {
		name string
		m    map[string]any
		key  string
		want string
	}{
		{"string", m, "sub", "123"},
		{"missing", m, "email", ""},
		{"not a string", m, "exp", ""},
		{"nil map", nil, "sub", ""},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := claim(c.m, c.key); got != c.want {
				t.Errorf("claim(%v, %q) = %q, want %q", c.m, c.key, got, c.want)
			}
		})
	}
}
