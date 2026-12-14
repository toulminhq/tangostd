//ff:func feature=feature type=rule control=sequence
//ff:what IsUserInPercentage — rule: 입력 user-id 의 결정론적 해시가 기준 비율(PercentageSpec 또는 입력 percentage) 안이면 +1, 아니면 -1
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsUserInPercentage is a rule: +1 when the deterministic hash of the input
// user-id falls below the rollout percentage (0.0–1.0), -1 otherwise. Uses
// hashPercentage, not rand. The percentage comes from a *PercentageSpec
// anywhere in backing (TANGO 기준 clause or Go .With); without one it is the
// input percentage (float64 or int64; also accepted as the typed Spec
// PercentageSpec). A missing or mistyped input is -1 with the input error as
// evidence.
func IsUserInPercentage(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	id, err := toulmin.Arg[string](ctx, backing, "user-id")
	if err != nil {
		return -1, err
	}
	var pct float64
	if ps, ok := specOf[*PercentageSpec](backing); ok {
		pct = ps.Percentage
	} else if pct, err = argNum(ctx, backing, "percentage"); err != nil {
		return -1, err
	}
	if hashPercentage(id) >= pct {
		return -1, nil
	}
	return 1, nil
}
