//ff:func feature=expression type=rule control=sequence
//ff:what IsNotIn — rule: negation of IsIn (tangdown 중 하나가 아니면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsNotIn is tangdown's not "is in" (중 하나가 아니면): the inverse of IsIn, so a
// missing value is +1.
func IsNotIn(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is in", "list", true)
}
