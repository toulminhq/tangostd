//ff:func feature=expression type=util control=sequence
//ff:what judge — reads value (nil kept, via Backing.Get) and the named right side, and decides a tango comparison
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// judge reads the left side "value" with toulmin.Backing.Get, not toulmin.Arg:
// nil is a value these rules judge (empty, equal to nothing), so it must
// reach compare. A missing input (no InSpec, absent path or top-level ref) is
// tango's no-value (ok=false). When rhsName is set the right side is read
// with toulmin.OptArg: tango ignores whether the right side resolved, so a
// missing one is nil. Inputs are read as any, so no value is a type error;
// like tango the comparison works on the "%v" forms.
func judge(ctx toulmin.Context, backing toulmin.Backing, op, rhsName string, negate bool) (float64, any) {
	lhs, ok := backing.Get(ctx, "value")
	var rhs any
	if rhsName != "" {
		rhs, _ = toulmin.OptArg[any](ctx, backing, rhsName)
	}
	return decide(op, lhs, ok, rhs, rhsName != "", negate)
}
