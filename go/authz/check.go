//ff:func feature=authz type=rule control=sequence
//ff:what Check — rule: authz 판정 그래프(기본 거부 ← OPA 허용·DISABLE_AUTHZ)로 허용이면 +1, 거부면 -1(근거 error)
package authz

import (
	"os"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Check is the authorization rule. It evaluates the OPA query
// data.authz.allow against the policy loaded by Init and returns +1 when the
// policy allows, -1 otherwise. The evidence of a -1 is the error that caused
// it; the evidence of a +1 is nil.
//
// Inputs:
//   - action (string, required) — OPA input.action
//   - resource (string, required) — OPA input.resource
//   - resource-id (string, optional) — OPA input.resource_id
//   - claim (any, optional) — OPA input.claims; json-marshalled by OPA, so a
//     struct with JSON tags controls the rego keys. nil becomes an empty map
//     so rego never observes null.
//   - owners (map[string]map[string]any, optional) — the caller-loaded
//     ownership lookup, injected as data.owners
//     (owners[resource][resourceID] = ownerID). nil becomes an empty map.
//
// The Go context for OPA evaluation is toulmin.GoContext(ctx).
// DISABLE_AUTHZ=1 bypasses the check (+1).
//
// The judgment is authzGraph: denyByDefault, rebutted by policyAllows (the
// OPA evaluation) and undercut by authzDisabled. The -1 evidence is
// policyAllows' evidence.
//
// @error 403 — forbidden (denied, not initialized, bad input, or OPA failure)
func Check(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	input, owners, inputErr := checkInput(ctx, backing)
	facts := toulmin.NewContext()
	facts.Set("disabled", os.Getenv("DISABLE_AUTHZ") == "1")
	facts.Set("policy", globalPolicy)
	facts.Set("input", input)
	facts.Set("owners", owners)
	facts.Set("go-ctx", toulmin.GoContext(ctx))
	if inputErr != nil {
		facts.Set("input-error", inputErr)
	}
	results, err := authzGraph.Evaluate(facts, toulmin.EvalOption{Trace: true})
	if err != nil {
		return -1, err
	}
	if results[0].Verdict > 0 {
		return -1, denialReason(results[0].Trace)
	}
	return 1, nil
}
