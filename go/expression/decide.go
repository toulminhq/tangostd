//ff:func feature=expression type=util control=sequence
//ff:what decide — compares, optionally negates, and returns ±1 with tangdown's witness Fact
package expression

import (
	"fmt"

	"github.com/tangine/tangine/go/pkg/tangine"
)

// decide applies op to (lhs, ok) and rhs, inverts the result when negate is
// set (tangdown's not: the witness is unchanged), and returns +1 or -1 with a
// tangine.Fact like tangdown's Compare witness: Where is the input name
// "value", Expected is "<op>" or "<op> <rhs>", Actual is lhs (nil when the
// input has no value).
func decide(op string, lhs any, ok bool, rhs any, hasRhs, negate bool) (float64, any) {
	b := compare(op, lhs, ok, rhs) != negate
	expected := op
	if hasRhs {
		expected = op + " " + fmt.Sprintf("%v", rhs)
	}
	var actual any
	if ok {
		actual = lhs
	}
	fact := tangine.Fact{Where: "value", Expected: expected, Actual: actual}
	if b {
		return 1, fact
	}
	return -1, fact
}
