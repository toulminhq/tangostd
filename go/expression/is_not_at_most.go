//ff:func feature=expression type=rule control=sequence
//ff:what IsNotAtMost — rule: negation of IsAtMost (tango 이하가 아니면): +1, else -1
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsNotAtMost is tango's not "is at most" (이하가 아니면): the inverse of IsAtMost,
// so a missing or unparsable side is +1.
func IsNotAtMost(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return judge(ctx, backing, "is at most", "target", true)
}
