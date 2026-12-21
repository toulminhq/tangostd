//ff:func feature=expression type=rule control=sequence
//ff:what IsNotAtLeast — rule: negation of IsAtLeast (tangdown 이상이 아니면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsNotAtLeast is tangdown's not "is at least" (이상이 아니면): the inverse of
// IsAtLeast, so a missing or unparsable side is +1.
func IsNotAtLeast(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is at least", "target", true)
}
