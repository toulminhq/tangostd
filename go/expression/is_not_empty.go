//ff:func feature=expression type=rule control=sequence
//ff:what IsNotEmpty — rule: value is not empty (tango `f` 가 비어 있지 않으면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsNotEmpty is tango's "is not empty": +1 when value is present, non-nil and
// does not "%v"-format to "", else -1.
func IsNotEmpty(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	return judge(ctx, specs, "is not empty", "", false)
}
