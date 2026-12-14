//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsUnderBudgetInputs — IsUnderBudget의 예산 이하·초과와 amount·budget 입력 오류
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsUnderBudgetInputs covers every branch of IsUnderBudget: under,
// equal and over the remaining budget (literal and ctx path), a missing
// amount, and a missing, mistyped or nil budget.
func TestIsUnderBudgetInputs(t *testing.T) {
	amount := toulmin.InSpec{Name: "amount", Value: int64(10000)}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"under", toulmin.Backing{amount, toulmin.InSpec{Name: "budget", Value: &Budget{Remaining: 20000}}}, 1, false},
		{"equal", toulmin.Backing{amount, toulmin.InSpec{Name: "budget", Value: &Budget{Remaining: 10000}}}, 1, false},
		{"over", toulmin.Backing{amount, toulmin.InSpec{Name: "budget", Value: &Budget{Remaining: 5000}}}, -1, false},
		{"from ctx paths", toulmin.Backing{
			toulmin.InSpec{Name: "amount", Path: []string{"amount"}},
			toulmin.InSpec{Name: "budget", Path: []string{"budget"}},
		}, 1, false},
		{"missing amount", toulmin.Backing{toulmin.InSpec{Name: "budget", Value: &Budget{Remaining: 20000}}}, -1, true},
		{"missing budget", toulmin.Backing{amount}, -1, true},
		{"wrong-type budget", toulmin.Backing{amount, toulmin.InSpec{Name: "budget", Value: "not-a-budget"}}, -1, true},
		{"nil budget", toulmin.Backing{amount, toulmin.InSpec{Name: "budget", Value: (*Budget)(nil)}}, -1, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("amount", 5000.0)
	ctx.Set("budget", &Budget{Remaining: 10000})
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsUnderBudget(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
