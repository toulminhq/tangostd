//ff:func feature=authz type=rule control=sequence
//ff:what Check — rule: authz 판정 그래프(기본 거부 ← 호스트 허용·DISABLE_AUTHZ)로 허용이면 +1, 거부면 -1(근거 error)
package authz

import (
	"os"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Check applies the registered rule to the original context and backing.
// @error 403 — missing rule, malformed input or denied request
func Check(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	facts := toulmin.NewContext()
	disabled := os.Getenv("DISABLE_AUTHZ") == "1"
	facts.Set("disabled", disabled)
	if !disabled {
		facts.Set("policy", globalPolicy)
		facts.Set("ctx", ctx)
		facts.Set("backing", backing)
		if err := checkInput(ctx, backing); err != nil {
			facts.Set("input-error", err)
		}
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
