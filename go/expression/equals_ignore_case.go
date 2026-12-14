//ff:func feature=expression type=rule control=sequence
//ff:what EqualsIgnoreCase — rule: value equals target in "%v" form ignoring Unicode case: +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// EqualsIgnoreCase is Equals with Unicode case folding (strings.EqualFold on
// the "%v" forms): +1 when value is present and its "%v" form equals
// target's ignoring case, else -1. Whitespace is not trimmed. A missing value
// is -1; a missing target is nil.
func EqualsIgnoreCase(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return judge(ctx, backing, "equals ignoring case", "target", false)
}
