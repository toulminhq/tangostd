//ff:func feature=expression type=rule control=sequence
//ff:what IsAtLeast — rule: value >= target as float64 (tango 이상이면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsAtLeast is tango's "is at least": both "%v" forms parsed as float64, +1
// when value >= target. A missing value or a side that does not parse is -1.
func IsAtLeast(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return judge(ctx, backing, "is at least", "target", false)
}
