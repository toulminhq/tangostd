//ff:func feature=policy type=rule control=sequence
//ff:what IsAuthenticated: 입력 user 가 있으면 +1, 없으면 -1
package policy

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsAuthenticated is a rule: +1 when the input user is present and non-nil,
// -1 otherwise (evidence nil). user is optional and may be of any type.
func IsAuthenticated(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	user, _ := backing.Get(ctx, "user")
	if isNilValue(user) {
		return -1, nil
	}
	return 1, nil
}
