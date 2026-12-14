//ff:func feature=approve type=rule control=sequence
//ff:what IsBudgetFrozen — rule: 예산(budget)이 동결되었으면 +1, 아니면 -1
package approve

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// IsBudgetFrozen is a rule: +1 when budget is frozen, -1 otherwise. A
// missing, mistyped or nil budget is -1 with an error as evidence.
func IsBudgetFrozen(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	b, err := toulmin.Arg[*Budget](ctx, backing, "budget")
	if err != nil {
		return -1, err
	}
	if b == nil {
		return -1, fmt.Errorf("approve: input %q is nil", "budget")
	}
	if !b.Frozen {
		return -1, nil
	}
	return 1, nil
}
