//ff:func feature=expression type=rule control=sequence
//ff:what IsNotEmpty — rule: value is not empty (tangdown `f` 가 비어 있지 않으면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsNotEmpty is tangdown's "is not empty": +1 when value is present, non-nil and
// does not "%v"-format to "", else -1.
func IsNotEmpty(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is not empty", "", false)
}
