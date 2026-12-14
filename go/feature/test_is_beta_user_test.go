//ff:func feature=feature type=rule control=iteration dimension=1
//ff:what TestIsBetaUser — tests IsBetaUser reading the user's attributes through an InSpec ctx path
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsBetaUser(t *testing.T) {
	tests := []struct {
		name string
		attr map[string]any
		want float64
	}{
		{"set", map[string]any{"beta": true}, 1},
		{"unset", map[string]any{"beta": false}, -1},
		{"no attr", map[string]any{}, -1},
	}
	backing := toulmin.Backing{toulmin.InSpec{Name: "beta", Path: []string{"attributes", "beta"}}}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("attributes", tt.attr)
			got, _ := IsBetaUser(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
