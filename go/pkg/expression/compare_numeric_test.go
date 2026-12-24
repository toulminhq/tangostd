//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCompareNumeric — 두 쪽이 수로 읽히면 연산자대로 비교하고, 하나라도 수가 아니면 false
package expression

import "testing"

// TestCompareNumeric covers both branches of compareNumeric: an input that is
// not a finite number (false) and two numbers compared by op.
func TestCompareNumeric(t *testing.T) {
	cases := []struct {
		name     string
		op       string
		lhs, rhs any
		want     bool
	}{
		{"not a number", "is at least", "x", int64(1), false},
		{"NaN", "is at most", "NaN", int64(1), false},
		{"greater", "is greater than", int64(3), "2", true},
		{"not less", "is less than", 3.5, int64(2), false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if got := compareNumeric(c.op, c.lhs, c.rhs); got != c.want {
				t.Errorf("compareNumeric(%q, %v, %v) = %v, want %v", c.op, c.lhs, c.rhs, got, c.want)
			}
		})
	}
}
