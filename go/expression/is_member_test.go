//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsMember — 값이 없거나 nil이면 소속 아님, StringList·[]string·[]any·쉼표 목록 rhs마다 소속을 판정한다
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsMember covers every branch of isMember: no value, a nil lhs, and each
// rhs form (StringList, []string, []any, comma-separated list).
func TestIsMember(t *testing.T) {
	cases := []struct {
		name string
		lhs  any
		ok   bool
		rhs  any
		want bool
	}{
		{"no value", "a", false, "a", false},
		{"nil lhs", nil, true, "a", false},
		{"StringList", "b", true, toulmin.NewStringListSpec("roles", []string{"a", "b"}), true},
		{"[]string", int64(2), true, []string{"1", "2"}, true},
		{"[]string miss", "c", true, []string{"a", "b"}, false},
		{"[]any", "2", true, []any{int64(2)}, true},
		{"comma list", "b", true, "a, b", true},
		{"comma list miss", "c", true, "a, b", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := isMember(c.lhs, c.ok, c.rhs); got != c.want {
				t.Errorf("isMember(%v, %v, %v) = %v, want %v", c.lhs, c.ok, c.rhs, got, c.want)
			}
		})
	}
}
