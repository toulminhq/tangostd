//ff:func feature=expression type=rule control=sequence
//ff:what IsNotTrue — rule: negation of IsTrue (tango `x` 이 아니고 = not equals true)
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsNotTrue is tango's negated bare boolean (`x` 이 아니고) — not
// (`x` equals "true"): +1 unless value's "%v" form is exactly "true", so a
// missing value is +1.
func IsNotTrue(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	lhs, ok := specs.Get(ctx, "value")
	return decide("equals", lhs, ok, "true", true, true)
}
