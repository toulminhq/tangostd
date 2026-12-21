//ff:func feature=expression type=util control=sequence
//ff:what judge — reads value (nil kept, via Backing.Get) and the named right side, and decides a tangdown comparison
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// judge reads the left side "value" with tangine.Backing.Get, not tangine.Arg:
// nil is a value these rules judge (empty, equal to nothing), so it must
// reach compare. A missing input (no InSpec, absent path or top-level ref) is
// tangdown's no-value (ok=false). When rhsName is set the right side is read
// with tangine.OptArg: tangdown ignores whether the right side resolved, so a
// missing one is nil. Inputs are read as any, so no value is a type error;
// like tangdown the comparison works on the "%v" forms.
func judge(ctx tangine.Context, backing tangine.Backing, op, rhsName string, negate bool) (float64, any) {
	lhs, ok := backing.Get(ctx, "value")
	var rhs any
	if rhsName != "" {
		rhs, _ = tangine.OptArg[any](ctx, backing, rhsName)
	}
	return decide(op, lhs, ok, rhs, rhsName != "", negate)
}
