//ff:func feature=expression type=rule control=sequence
//ff:what IsEmpty — rule: value is empty (tango `f` 가 비어 있으면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsEmpty is tango's "is empty": +1 when value is missing, nil, or
// "%v"-formats to "", else -1.
func IsEmpty(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	return judge(ctx, specs, "is empty", "", false)
}
