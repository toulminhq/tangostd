//ff:func feature=authz type=rule control=iteration dimension=1
//ff:what TestAuthzDisabled — disabled 사실이 true일 때만 +1, 없거나 false면 -1
package authz

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestAuthzDisabled covers both branches of authzDisabled.
func TestAuthzDisabled(t *testing.T) {
	cases := []struct {
		name  string
		facts map[string]any
		want  float64
	}{
		{"disabled", map[string]any{"disabled": true}, 1},
		{"enabled", map[string]any{"disabled": false}, -1},
		{"no fact", nil, -1},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			for k, v := range c.facts {
				ctx.Set(k, v)
			}
			if got, ev := authzDisabled(ctx, nil); got != c.want || ev != nil {
				t.Errorf("authzDisabled = (%v, %v), want (%v, nil)", got, ev, c.want)
			}
		})
	}
}
