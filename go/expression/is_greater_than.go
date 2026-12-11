//ff:func feature=expression type=rule control=sequence
//ff:what IsGreaterThan — rule: value > target as float64 (tango 보다 크면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsGreaterThan is tango's "is greater than": both "%v" forms parsed as
// float64, +1 when value > target. A missing value or a side that does not
// parse is -1.
func IsGreaterThan(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	return judge(ctx, specs, "is greater than", "target", false)
}
