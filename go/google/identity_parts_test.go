//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestIdentityParts — sub·email을 다듬고 email을 소문자로, sub가 비거나 email 꼴이 틀리거나 255바이트를 넘으면 ok=false
package google

import (
	"strings"
	"testing"
)

// TestIdentityParts covers identityParts on a valid identity and on each way
// it is not one.
func TestIdentityParts(t *testing.T) {
	cases := []struct {
		name       string
		sub, email string
		wantSub    string
		wantEmail  string
		wantAt     int
		ok         bool
	}{
		{"valid", " 123 ", " Person@Gmail.com ", "123", "person@gmail.com", 6, true},
		{"blank sub", " ", "a@b.c", "", "a@b.c", 1, false},
		{"no at", "1", "person", "1", "person", -1, false},
		{"at first", "1", "@b.c", "1", "@b.c", 0, false},
		{"at last", "1", "a@", "1", "a@", 1, false},
		{"long email", "1", strings.Repeat("a", 250) + "@x.com", "1", strings.Repeat("a", 250) + "@x.com", 250, false},
		{"long sub", strings.Repeat("1", 256), "a@b.c", strings.Repeat("1", 256), "a@b.c", 1, false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			sub, email, at, ok := identityParts(c.sub, c.email)
			if sub != c.wantSub || email != c.wantEmail || at != c.wantAt || ok != c.ok {
				t.Errorf("identityParts = (%q, %q, %d, %v), want (%q, %q, %d, %v)", sub, email, at, ok, c.wantSub, c.wantEmail, c.wantAt, c.ok)
			}
		})
	}
}
