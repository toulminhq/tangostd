//ff:func feature=approve type=util control=iteration dimension=1
//ff:what TestNonFinite — NaN·무한 금액은 소액·예산 안으로 판정되지 않고, 빈 결재자 역할은 빈 기준 역할과 맞지 않는다 (정상 값은 그대로)
package approve

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNonFinite(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	budget := &Budget{Remaining: 1000}
	cases := []struct {
		name    string
		rule    func(toulmin.Context, toulmin.Backing) (float64, any)
		backing toulmin.Backing
		want    float64
	}{
		{"IsSmallAmount NaN", IsSmallAmount, toulmin.Backing{in("amount", math.NaN()), in("max", 100.0)}, -1},
		{"IsSmallAmount -Inf", IsSmallAmount, toulmin.Backing{in("amount", math.Inf(-1)), in("max", 100.0)}, -1},
		{"IsSmallAmount ok", IsSmallAmount, toulmin.Backing{in("amount", 50.0), in("max", 100.0)}, 1},
		{"IsUnderBudget NaN", IsUnderBudget, toulmin.Backing{in("amount", math.NaN()), in("budget", budget)}, -1},
		{"IsUnderBudget ok", IsUnderBudget, toulmin.Backing{in("amount", 10.0), in("budget", budget)}, 1},
		{"IsAboveLevel +Inf", IsAboveLevel, toulmin.Backing{in("approver-level", math.Inf(1)), in("level", int64(3))}, -1},
		{"HasApprovalRole empty vs empty", HasApprovalRole, toulmin.Backing{in("approver-role", ""), in("role", "")}, -1},
		{"HasApprovalRole same", HasApprovalRole, toulmin.Backing{in("approver-role", "cfo"), in("role", "cfo")}, 1},
	}
	for _, c := range cases {
		if v, _ := c.rule(ctx, c.backing); v != c.want {
			t.Errorf("%s: got %v, want %v", c.name, v, c.want)
		}
	}
}
