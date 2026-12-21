//ff:func feature=expression type=rule control=sequence
//ff:what IsNotGreaterThan — rule: negation of IsGreaterThan (tangdown 보다 크지 않으면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsNotGreaterThan is tangdown's not "is greater than" (보다 크지 않으면): the inverse
// of IsGreaterThan, so a missing or unparsable side is +1.
func IsNotGreaterThan(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is greater than", "target", true)
}
