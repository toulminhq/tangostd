//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestContainsEqual — 원소 하나가 Equals 규칙으로 같으면 true, 없으면 false
package expression

import "testing"

// TestContainsEqual covers containsEqual: a match by "%v" form, no match, an
// empty list, and a nil element that matches nothing.
func TestContainsEqual(t *testing.T) {
	cases := []struct {
		name  string
		lhs   any
		items []any
		want  bool
	}{
		{"match by %v form", "2", []any{int64(1), int64(2)}, true},
		{"no match", "3", []any{int64(1), int64(2)}, false},
		{"empty list", "1", nil, false},
		{"nil element", "<nil>", []any{nil}, false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := containsEqual(c.lhs, c.items); got != c.want {
				t.Errorf("containsEqual(%v, %v) = %v, want %v", c.lhs, c.items, got, c.want)
			}
		})
	}
}
