//ff:func feature=approve type=rule control=sequence
//ff:what IsSmallAmount — rule: 요청 금액(amount)이 기준 임계값 이하면 +1, 아니면 -1
package approve

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsSmallAmount is a rule: +1 when amount is at or below the threshold, -1
// otherwise. The threshold is the Max of a typed *ThresholdSpec when one is
// attached (타입 Spec ThresholdSpec로도 받는다), else the max input. Both
// numbers may be float64, int64 (TANGO literal) or int. A missing or
// mistyped input is -1 with the input error as evidence.
func IsSmallAmount(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	amount, err := numArg(ctx, specs, "amount")
	if err != nil {
		return -1, err
	}
	var limit float64
	if ts, ok := specs.Find("ThresholdSpec").(*ThresholdSpec); ok {
		limit = ts.Max
	} else if limit, err = numArg(ctx, specs, "max"); err != nil {
		return -1, err
	}
	if amount > limit {
		return -1, nil
	}
	return 1, nil
}
