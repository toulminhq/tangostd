//ff:func feature=authz type=rule control=sequence
//ff:what denyByDefault — rule: 접근은 기본으로 거부된다 (authz 판정 그래프의 일반 규칙, 늘 +1)
package authz

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// denyByDefault is the general rule of the authz graph: access is denied
// unless the OPA policy allows it (policyAllows) or authorization is
// switched off (authzDisabled).
func denyByDefault(toulmin.Context, toulmin.Backing) (float64, any) {
	return 1, nil
}
