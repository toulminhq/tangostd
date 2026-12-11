//ff:func feature=expression type=rule control=sequence
//ff:what IsNotIn — rule: negation of IsIn (tango 중 하나가 아니면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsNotIn is tango's not "is in" (중 하나가 아니면): the inverse of IsIn, so a
// missing value is +1.
func IsNotIn(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	return judge(ctx, specs, "is in", "list", true)
}
