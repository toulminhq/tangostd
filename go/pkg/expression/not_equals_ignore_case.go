//ff:func feature=expression type=rule control=sequence
//ff:what NotEqualsIgnoreCase — rule: negation of EqualsIgnoreCase: +1, else -1
package expression

import "github.com/tangine/tangine/go/pkg/tangine"

// NotEqualsIgnoreCase is the inverse of EqualsIgnoreCase, so a missing value
// is +1.
func NotEqualsIgnoreCase(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	return judge(ctx, backing, "equals ignoring case", "target", true)
}
