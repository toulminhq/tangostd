//ff:func feature=authz type=util control=sequence
//ff:what checkInput — Check 의 입력(action·resource 필수, resource-id·owners·claim 선택)을 OPA input 과 data.owners 로 읽는다
package authz

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// checkInput reads Check's inputs into the OPA input document (claims,
// action, resource, resource_id) and the data.owners lookup. A nil claim or
// owners becomes an empty map so rego never observes null. A missing or
// mistyped input is the error.
func checkInput(ctx toulmin.Context, backing toulmin.Backing) (map[string]any, map[string]map[string]any, error) {
	action, err := toulmin.Arg[string](ctx, backing, "action")
	if err != nil {
		return nil, nil, err
	}
	resource, err := toulmin.Arg[string](ctx, backing, "resource")
	if err != nil {
		return nil, nil, err
	}
	resourceID, err := toulmin.OptArg[string](ctx, backing, "resource-id")
	if err != nil {
		return nil, nil, err
	}
	owners, err := toulmin.OptArg[map[string]map[string]any](ctx, backing, "owners")
	if err != nil {
		return nil, nil, err
	}
	if owners == nil {
		owners = map[string]map[string]any{}
	}
	claims, _ := backing.Get(ctx, "claim")
	if claims == nil {
		claims = map[string]any{}
	}
	return map[string]any{"claims": claims, "action": action, "resource": resource, "resource_id": resourceID}, owners, nil
}
