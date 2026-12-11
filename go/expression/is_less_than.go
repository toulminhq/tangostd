//ff:func feature=expression type=rule control=sequence
//ff:what IsLessThan — rule: value < target as float64 (tango 보다 작으면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsLessThan is tango's "is less than": both "%v" forms parsed as float64, +1
// when value < target. A missing value or a side that does not parse is -1.
func IsLessThan(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	return judge(ctx, specs, "is less than", "target", false)
}
