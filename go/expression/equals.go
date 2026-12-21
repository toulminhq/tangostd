//ff:func feature=expression type=rule control=sequence
//ff:what Equals — rule: value equals target in "%v" form (tangdown 와 같으면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// Equals is tangdown's "equals": +1 when value is present and its "%v" form
// equals target's (so int64(5) equals "5"), else -1. A missing value is -1; a
// missing target is nil.
func Equals(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "equals", "target", false)
}
