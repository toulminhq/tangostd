//ff:func feature=expression type=rule control=sequence
//ff:what IsAtMost — rule: value <= target as float64 (tango 이하면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsAtMost is tango's "is at most": both "%v" forms parsed as float64, +1 when
// value <= target. A missing value or a side that does not parse is -1.
func IsAtMost(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return judge(ctx, backing, "is at most", "target", false)
}
