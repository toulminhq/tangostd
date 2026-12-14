//ff:func feature=approve type=rule control=sequence
//ff:what IsCEOOverride — rule: 결재자 역할(approver-role)이 "ceo"이면 +1, 아니면 -1
package approve

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsCEOOverride is a rule: +1 when approver-role is "ceo", -1 otherwise. A
// missing or mistyped input is -1 with the input error as evidence.
func IsCEOOverride(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	role, err := toulmin.Arg[string](ctx, backing, "approver-role")
	if err != nil {
		return -1, err
	}
	if role != "ceo" {
		return -1, nil
	}
	return 1, nil
}
