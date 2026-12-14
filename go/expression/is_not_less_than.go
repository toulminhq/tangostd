//ff:func feature=expression type=rule control=sequence
//ff:what IsNotLessThan — rule: negation of IsLessThan (tango 보다 작지 않으면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsNotLessThan is tango's not "is less than" (보다 작지 않으면): the inverse of
// IsLessThan, so a missing or unparsable side is +1.
func IsNotLessThan(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return judge(ctx, backing, "is less than", "target", true)
}
