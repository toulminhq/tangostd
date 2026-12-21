//ff:func feature=expression type=rule control=sequence
//ff:what IsTrue — rule: value equals true (tangdown `x` 이면 = equals true): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsTrue is tangdown's bare boolean condition (`x` 이면), which tangdown
// parses as `x` equals "true": +1 when value's "%v" form is exactly "true"
// (bool true or the string "true"), else -1. A missing value is -1.
func IsTrue(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	lhs, ok := backing.Get(ctx, "value")
	return decide("equals", lhs, ok, "true", true, false)
}
