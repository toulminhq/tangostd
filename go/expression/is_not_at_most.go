//ff:func feature=expression type=rule control=sequence
//ff:what IsNotAtMost — rule: negation of IsAtMost (tangdown 이하가 아니면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsNotAtMost is tangdown's not "is at most" (이하가 아니면): the inverse of IsAtMost,
// so a missing or unparsable side is +1.
func IsNotAtMost(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is at most", "target", true)
}
