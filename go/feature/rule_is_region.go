//ff:func feature=feature type=rule control=sequence
//ff:what IsRegion — rule: 입력 user-region 이 기준 지역(RegionSpec 또는 입력 region)과 같으면 +1, 아니면 -1
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsRegion is a rule: +1 when the input user-region equals the target
// region, -1 otherwise. The target region comes from a *RegionSpec anywhere
// in backing (TANGO 기준 clause or Go .With); without one it is the input
// region (also accepted as the typed Spec RegionSpec). A missing or
// mistyped input is -1 with the input error as evidence.
func IsRegion(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	userRegion, err := toulmin.Arg[string](ctx, backing, "user-region")
	if err != nil {
		return -1, err
	}
	var region string
	if rs, ok := specOf[*RegionSpec](backing); ok {
		region = rs.Region
	} else if region, err = toulmin.Arg[string](ctx, backing, "region"); err != nil {
		return -1, err
	}
	if userRegion != region {
		return -1, nil
	}
	return 1, nil
}
