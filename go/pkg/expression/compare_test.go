//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCompare — 각 연산자가 tangdown처럼 판정하고, tangdown의 여덟 연산자 밖의 연산자는 false
package expression

import "testing"

// TestCompare covers every case of compare: each operator on a matching and
// a non-matching input, and an operator outside tangdown's eight (false, as in
// tangdown's compareVals).
func TestCompare(t *testing.T) {
	cases := []struct {
		name string
		op   string
		lhs  any
		ok   bool
		rhs  any
		want bool
	}{
		{"is empty: no value", "is empty", nil, false, nil, true},
		{"is empty: value", "is empty", "a", true, nil, false},
		{"is not empty: value", "is not empty", "a", true, nil, true},
		{"is not empty: no value", "is not empty", "a", false, nil, false},
		{"equals: same", "equals", int64(2), true, "2", true},
		{"equals: nil rhs", "equals", "a", true, nil, false},
		{"equals ignoring case: same", "equals ignoring case", "ABC", true, "abc", true},
		{"equals ignoring case: different", "equals ignoring case", "ABC", true, "abd", false},
		{"is in: member", "is in", "b", true, "a, b", true},
		{"is in: not member", "is in", "c", true, "a, b", false},
		{"is greater than", "is greater than", int64(3), true, int64(2), true},
		{"is less than: no value", "is less than", int64(1), false, int64(2), false},
		{"is at most", "is at most", int64(2), true, int64(2), true},
		{"is at least", "is at least", int64(1), true, int64(2), false},
		{"unknown operator", "is between", int64(1), true, int64(1), false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := compare(c.op, c.lhs, c.ok, c.rhs); got != c.want {
				t.Errorf("compare(%q, %v, %v, %v) = %v, want %v", c.op, c.lhs, c.ok, c.rhs, got, c.want)
			}
		})
	}
}
