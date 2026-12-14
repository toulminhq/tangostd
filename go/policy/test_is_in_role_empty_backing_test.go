//ff:func feature=policy type=rule control=sequence
//ff:what TestIsInRole_EmptyBacking — covers IsInRole with no role criterion (neither RoleSpec nor input role)
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInRole_EmptyBacking(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("user", &testUser{Role: "admin"})
	ctx.Set("role", "admin")

	backing := toulmin.Backing{
		toulmin.InSpec{Name: "user", Path: []string{"user"}},
		toulmin.InSpec{Name: "user-role", Path: []string{"role"}},
	}
	got, evidence := IsInRole(ctx, backing)
	if got != -1 {
		t.Errorf("expected -1 without a role criterion, got %v", got)
	}
	if _, ok := evidence.(error); !ok {
		t.Errorf("expected input error evidence, got %v", evidence)
	}
}
