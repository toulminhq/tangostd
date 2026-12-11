//ff:func feature=authz type=rule control=iteration dimension=1
//ff:what TestPolicyAllows — 정책이 허용하면 +1, 미초기화·입력 오류·평가 실패·결과 없음·bool 아님·false는 -1(근거 오류)
package authz

import (
	"context"
	"errors"
	"fmt"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestPolicyAllows covers every branch of policyAllows with the facts Check
// sets: an empty policy, an input error, an eval failure, an empty result, a
// non-bool or false allow, and an allow.
func TestPolicyAllows(t *testing.T) {
	inputErr := errors.New("bad input")
	input := map[string]any{"action": "Read", "resource_id": "9", "claims": map[string]any{"user_id": 42}}
	owners := map[string]map[string]any{"gig": {"9": 42}}
	cases := []struct {
		name     string
		policy   string
		inputErr error
		want     float64
		evPrefix string
	}{
		{"not initialized", "", nil, -1, "authz not initialized"},
		{"input error", "package authz\n\nallow := true\n", inputErr, -1, "bad input"},
		{"eval failure", "package authz\n\nallow if {", nil, -1, "OPA eval failed: "},
		{"undefined allow", "package authz\n\nallow if {\n\tinput.action == \"other\"\n}\n", nil, -1, "forbidden"},
		{"non-bool allow", "package authz\n\nallow := \"yes\"\n", nil, -1, "forbidden"},
		{"false allow", "package authz\n\nallow := false\n", nil, -1, "forbidden"},
		{"owner allow", "package authz\n\nallow if {\n\tdata.owners.gig[input.resource_id] == input.claims.user_id\n}\n", nil, 1, "<nil>"},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("policy", c.policy)
		ctx.Set("input", input)
		ctx.Set("owners", owners)
		ctx.Set("go-ctx", context.Background())
		ctx.Set("input-error", c.inputErr)
		got, ev := policyAllows(ctx, nil)
		if got != c.want || !strings.HasPrefix(fmt.Sprint(ev), c.evPrefix) {
			t.Errorf("%s: policyAllows = (%v, %v), want (%v, %s...)", c.name, got, ev, c.want, c.evPrefix)
		}
	}
}
