//ff:func feature=expression type=rule control=sequence
//ff:what NotEquals — rule: negation of Equals (tangdown 같지 않으면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// NotEquals is tangdown's not "equals" (같지 않으면): the inverse of Equals, so a
// missing value is +1.
func NotEquals(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "equals", "target", true)
}
