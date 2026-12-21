//ff:func feature=expression type=rule control=sequence
//ff:what IsEmpty — rule: value is empty (tangdown `f` 가 비어 있으면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsEmpty is tangdown's "is empty": +1 when value is missing, nil, or
// "%v"-formats to "", else -1.
func IsEmpty(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is empty", "", false)
}
