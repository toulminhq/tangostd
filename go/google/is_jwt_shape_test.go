//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestIsJWTShape — base64url 세 조각이면 true, 비었거나 너무 길거나 점 수가 틀리거나 조각이 틀리면 false
package google

import (
	"strings"
	"testing"
)

// TestIsJWTShape covers every branch of isJWTShape.
func TestIsJWTShape(t *testing.T) {
	cases := []struct {
		name  string
		token string
		want  bool
	}{
		{"jwt", "aa.bb.cc", true},
		{"empty", "", false},
		{"too long", strings.Repeat("a", maxTokenLen-3) + ".b.c", false},
		{"two parts", "a.b", false},
		{"four parts", "a.b.c.d", false},
		{"empty part", "a..c", false},
		{"bad character", "a.b.c&x", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := isJWTShape(c.token); got != c.want {
				t.Errorf("isJWTShape(%q) = %v, want %v", c.token, got, c.want)
			}
		})
	}
}
