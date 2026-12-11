//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestIsBase64URLPart — 비지 않고 base64url 문자만 있으면 true, 빈 문자열이나 다른 문자가 있으면 false
package google

import "testing"

// TestIsBase64URLPart covers isBase64URLPart on every character class and on
// the rejections.
func TestIsBase64URLPart(t *testing.T) {
	cases := []struct {
		part string
		want bool
	}{
		{"", false},
		{"AZaz09-_", true},
		{"ab=", false},
		{"a+b", false},
		{"가", false},
	}
	for _, c := range cases {
		if got := isBase64URLPart(c.part); got != c.want {
			t.Errorf("isBase64URLPart(%q) = %v, want %v", c.part, got, c.want)
		}
	}
}
