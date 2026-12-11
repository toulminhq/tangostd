//ff:func feature=expression type=rule control=sequence
//ff:what IsTrue — rule: value equals true (tango `x` 이면 = equals true): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsTrue is tango's bare boolean condition (`x` 이면), which tango
// parses as `x` equals "true": +1 when value's "%v" form is exactly "true"
// (bool true or the string "true"), else -1. A missing value is -1.
func IsTrue(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	lhs, ok := specs.Get(ctx, "value")
	return decide("equals", lhs, ok, "true", true, false)
}
