//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestDecide — 판정을 +1·-1로 돌려주고 not이면 뒤집으며, Fact의 Expected·Actual을 tangdown 증인처럼 채운다
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

// TestDecide covers every branch of decide: with and without a right side,
// with and without a value, and a true, false and negated result.
func TestDecide(t *testing.T) {
	cases := []struct {
		name   string
		op     string
		lhs    any
		ok     bool
		rhs    any
		hasRhs bool
		negate bool
		want   float64
		fact   tangine.Fact
	}{
		{"true with rhs", "equals", "a", true, "a", true, false, 1,
			tangine.Fact{Where: "value", Expected: "equals a", Actual: "a"}},
		{"false with rhs", "equals", "a", true, "b", true, false, -1,
			tangine.Fact{Where: "value", Expected: "equals b", Actual: "a"}},
		{"no value, no rhs", "is empty", "ignored", false, nil, false, false, 1,
			tangine.Fact{Where: "value", Expected: "is empty", Actual: nil}},
		{"negated", "is empty", "ignored", false, nil, false, true, -1,
			tangine.Fact{Where: "value", Expected: "is empty", Actual: nil}},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := decide(c.op, c.lhs, c.ok, c.rhs, c.hasRhs, c.negate)
			if got != c.want {
				t.Errorf("verdict = %v, want %v", got, c.want)
			}
			if ev != c.fact {
				t.Errorf("fact = %#v, want %#v", ev, c.fact)
			}
		})
	}
}
