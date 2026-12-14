//ff:func feature=authz type=rule control=sequence
//ff:what policyAllows — counter: 로드한 OPA 정책의 data.authz.allow 가 true 면 +1, 아니면 -1(근거: 미초기화·입력 오류·평가 실패·forbidden)
package authz

import (
	"context"
	"errors"
	"fmt"

	"github.com/open-policy-agent/opa/v1/rego"
	"github.com/open-policy-agent/opa/v1/storage/inmem"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// policyAllows rebuts denyByDefault when the OPA query data.authz.allow is
// true for the "input" fact with the "owners" fact as data.owners, under the
// "policy" fact. Its -1 evidence is why it does not: the policy is not
// loaded, the "input-error" fact, an evaluation failure, or "forbidden" (no
// result, a non-bool or false).
func policyAllows(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	policy, _ := ctx.Get("policy")
	if policy == "" {
		return -1, errors.New("authz not initialized")
	}
	if v, _ := ctx.Get("input-error"); v != nil {
		return -1, v
	}
	input, _ := ctx.Get("input")
	owners, _ := ctx.Get("owners")
	goCtx, _ := ctx.Get("go-ctx")
	result, err := rego.New(
		rego.Query("data.authz.allow"),
		rego.Module("policy.rego", policy.(string)),
		rego.Store(inmem.NewFromObject(map[string]any{"owners": owners})),
		rego.Input(input),
	).Eval(goCtx.(context.Context))
	if err != nil {
		return -1, fmt.Errorf("OPA eval failed: %w", err)
	}
	if len(result) == 0 {
		return -1, errors.New("forbidden")
	}
	if allowed, ok := result[0].Expressions[0].Value.(bool); !ok || !allowed {
		return -1, errors.New("forbidden")
	}
	return 1, nil
}
