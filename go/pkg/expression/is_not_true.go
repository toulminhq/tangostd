//ff:func feature=expression type=rule control=sequence
//ff:what IsNotTrue — rule: negation of IsTrue (tangdown `x` 이 아니고 = not equals true)
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsNotTrue is tangdown's negated bare boolean (`x` 이 아니고) — not
// (`x` equals "true"): +1 unless value's "%v" form is exactly "true", so a
// missing value is +1.
func IsNotTrue(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	lhs, ok := backing.Get(ctx, "value")
	return decide("equals", lhs, ok, "true", true, true)
}
