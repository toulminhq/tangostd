//ff:func feature=authz type=rule control=sequence
//ff:what authzDisabled — except: DISABLE_AUTHZ=1 이면 +1 (기본 거부를 무효로 한다)
package authz

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// authzDisabled undercuts denyByDefault when the "disabled" fact
// (DISABLE_AUTHZ=1) is set: no policy, input or evaluation is needed then.
func authzDisabled(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	if v, _ := ctx.Get("disabled"); v != true {
		return -1, nil
	}
	return 1, nil
}
