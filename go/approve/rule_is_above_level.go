//ff:func feature=approve type=rule control=sequence
//ff:what IsAboveLevel — rule: 결재자 레벨(approver-level)이 기준 최소 레벨 이상이면 +1, 아니면 -1
package approve

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsAboveLevel is a rule: +1 when approver-level is at or above the minimum
// level, -1 otherwise. The minimum is the Level of a typed *ApproverSpec when
// one is attached (타입 Spec ApproverSpec로도 받는다), else the level input.
// Both numbers may be int64 (TANGO literal), int or float64. A missing or
// mistyped input is -1 with the input error as evidence.
func IsAboveLevel(ctx toulmin.Context, specs toulmin.Specs) (float64, any) {
	have, err := numArg(ctx, specs, "approver-level")
	if err != nil {
		return -1, err
	}
	var minLevel float64
	if as, ok := specs.Find("ApproverSpec").(*ApproverSpec); ok {
		minLevel = float64(as.Level)
	} else if minLevel, err = numArg(ctx, specs, "level"); err != nil {
		return -1, err
	}
	if have < minLevel {
		return -1, nil
	}
	return 1, nil
}
