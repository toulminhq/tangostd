//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestInCommaList — 공백을 다듬은 쉼표 항목과 같으면 소속이고, 빈 항목은 건너뛴다
package expression

import "testing"

// TestInCommaList covers inCommaList: a trimmed match, no match, and empty
// items that never match "".
func TestInCommaList(t *testing.T) {
	cases := []struct {
		name     string
		lhs, rhs string
		want     bool
	}{
		{"trimmed match", "b", "a, b ,c", true},
		{"no match", "d", "a,b,c", false},
		{"empty lhs, empty rhs", "", "", false},
		{"empty lhs, empty item", "", "a,,b", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := inCommaList(c.lhs, c.rhs); got != c.want {
				t.Errorf("inCommaList(%q, %q) = %v, want %v", c.lhs, c.rhs, got, c.want)
			}
		})
	}
}
