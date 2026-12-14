//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsCEOOverride — tests IsCEOOverride rule
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsCEOOverride(t *testing.T) {
	tests := []struct {
		name string
		role string
		want float64
	}{
		{"ceo", "ceo", 1},
		{"not ceo", "manager", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("approverRole", tt.role)
			in := toulmin.InSpec{Name: "approver-role", Path: []string{"approverRole"}}
			got, _ := IsCEOOverride(ctx, toulmin.Backing{in})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
