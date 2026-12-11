//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsBudgetFrozenInputs — IsBudgetFrozen의 동결·비동결·없음·nil·타입 오류
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsBudgetFrozenInputs covers every branch of IsBudgetFrozen: frozen and
// not frozen budgets (literal and ctx path), and a missing, mistyped or nil
// budget.
func TestIsBudgetFrozenInputs(t *testing.T) {
	cases := []struct {
		name    string
		specs   toulmin.Specs
		want    float64
		wantErr bool
	}{
		{"frozen", toulmin.Specs{toulmin.InSpec{Name: "budget", Value: &Budget{Frozen: true}}}, 1, false},
		{"not frozen", toulmin.Specs{toulmin.InSpec{Name: "budget", Value: &Budget{}}}, -1, false},
		{"frozen from ctx path", toulmin.Specs{toulmin.InSpec{Name: "budget", Path: []string{"budget"}}}, 1, false},
		{"missing", nil, -1, true},
		{"wrong type", toulmin.Specs{toulmin.InSpec{Name: "budget", Value: "not-a-budget"}}, -1, true},
		{"nil budget", toulmin.Specs{toulmin.InSpec{Name: "budget", Value: (*Budget)(nil)}}, -1, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("budget", &Budget{Frozen: true})
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsBudgetFrozen(ctx, c.specs)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
