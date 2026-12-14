//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsBudgetFrozen — tests IsBudgetFrozen rule
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsBudgetFrozen(t *testing.T) {
	tests := []struct {
		name   string
		frozen bool
		want   float64
	}{
		{"frozen", true, 1},
		{"not frozen", false, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("budget", &Budget{Frozen: tt.frozen})
			in := toulmin.InSpec{Name: "budget", Path: []string{"budget"}}
			got, _ := IsBudgetFrozen(ctx, toulmin.Backing{in})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
