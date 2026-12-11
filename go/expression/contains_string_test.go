//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestContainsString — 같은 문자열이 목록에 있으면 true, 없으면 false
package expression

import "testing"

// TestContainsString covers containsString: a match, no match (exact, case
// sensitive), and an empty list.
func TestContainsString(t *testing.T) {
	cases := []struct {
		name  string
		items []string
		want  string
		found bool
	}{
		{"match", []string{"a", "b"}, "b", true},
		{"case differs", []string{"a", "b"}, "B", false},
		{"empty list", nil, "a", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := containsString(c.items, c.want); got != c.found {
				t.Errorf("containsString(%v, %q) = %v, want %v", c.items, c.want, got, c.found)
			}
		})
	}
}
