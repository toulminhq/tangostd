//ff:func feature=expression type=rule control=sequence
//ff:what IsIn — rule: value is a member of list (tango 중 하나면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsIn is tango's "is in": +1 when value is present and is an item of list.
// list may be an array — a []any (TANGO array literal), whose elements are
// compared with value by the Equals rule ("%v" form, so int64(2) is in
// ["2"]), or a []string — or a toulmin.StringListSpec (anything with
// StringList()); string-list items are matched exactly against value's "%v"
// form. Any other list is a string of comma-separated, space-trimmed items
// (its "%v" form). A missing value is -1.
func IsIn(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return judge(ctx, backing, "is in", "list", false)
}
