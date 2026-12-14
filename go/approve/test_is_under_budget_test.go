//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsUnderBudget — tests IsUnderBudget rule
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsUnderBudget(t *testing.T) {
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "amount", Path: []string{"amount"}},
		toulmin.InSpec{Name: "budget", Path: []string{"budget"}},
	}
	tests := []struct {
		name      string
		amount    float64
		remaining float64
		want      float64
	}{
		{"under", 5000, 10000, 1},
		{"equal", 10000, 10000, 1},
		{"over", 15000, 10000, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("amount", tt.amount)
			ctx.Set("budget", &Budget{Remaining: tt.remaining})
			got, _ := IsUnderBudget(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
