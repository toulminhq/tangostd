//ff:func feature=mfa type=util control=iteration dimension=1
//ff:what TestNormalizeBackupCode — 다듬고 -·공백·탭을 지우고 소문자로 바꾼다
package mfa

import "testing"

// TestNormalizeBackupCode covers normalizeBackupCode.
func TestNormalizeBackupCode(t *testing.T) {
	cases := map[string]string{
		" ABCD-EFGH ": "abcdefgh",
		"ab cd\tef":   "abcdef",
		"":            "",
	}
	for in, want := range cases {
		if got := normalizeBackupCode(in); got != want {
			t.Errorf("normalizeBackupCode(%q) = %q, want %q", in, got, want)
		}
	}
}
