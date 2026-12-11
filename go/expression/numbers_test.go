//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNumbers — 두 쪽의 %v 꼴을 float64로 읽고, 읽히지 않거나 NaN·무한이면 false
package expression

import (
	"math"
	"testing"
)

// TestNumbers covers numbers: both sides parse, and each way one side fails
// (does not parse, NaN, ±Inf).
func TestNumbers(t *testing.T) {
	cases := []struct {
		name     string
		lhs, rhs any
		fv, tv   float64
		ok       bool
	}{
		{"both parse", int64(2), "3.5", 2, 3.5, true},
		{"lhs not a number", "x", 1, 0, 0, false},
		{"rhs not a number", 1, "y", 0, 0, false},
		{"lhs NaN", math.NaN(), 1, 0, 0, false},
		{"rhs NaN", 1, "NaN", 0, 0, false},
		{"lhs Inf", math.Inf(1), 1, 0, 0, false},
		{"rhs -Inf", 1, "-Inf", 0, 0, false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			fv, tv, ok := numbers(c.lhs, c.rhs)
			if fv != c.fv || tv != c.tv || ok != c.ok {
				t.Errorf("numbers(%v, %v) = (%v, %v, %v), want (%v, %v, %v)", c.lhs, c.rhs, fv, tv, ok, c.fv, c.tv, c.ok)
			}
		})
	}
}
