//ff:func feature=expression type=rule control=sequence
//ff:what IsGreaterThan — rule: value > target as float64 (tangdown 보다 크면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsGreaterThan is tangdown's "is greater than": both "%v" forms parsed as
// float64, +1 when value > target. A missing value or a side that does not
// parse is -1.
func IsGreaterThan(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is greater than", "target", false)
}
