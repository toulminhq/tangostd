//ff:func feature=expression type=rule control=sequence
//ff:what IsIn — rule: value is a member of list (tangdown 중 하나면): +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// IsIn is tangdown's "is in": +1 when value is present and is an item of list.
// list may be an array — a []any (TANGDOWN array literal), whose elements are
// compared with value by the Equals rule ("%v" form, so int64(2) is in
// ["2"]), or a []string — or a tangine.StringListSpec (anything with
// StringList()); string-list items are matched exactly against value's "%v"
// form. Any other list is a string of comma-separated, space-trimmed items
// (its "%v" form). A missing value is -1.
func IsIn(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "is in", "list", false)
}
