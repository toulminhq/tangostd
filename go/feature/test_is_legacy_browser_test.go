//ff:func feature=feature type=rule control=iteration dimension=1
//ff:what TestIsLegacyBrowser — tests IsLegacyBrowser reading the user's attributes through an InSpec ctx path
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsLegacyBrowser(t *testing.T) {
	tests := []struct {
		name string
		attr map[string]any
		want float64
	}{
		{"set", map[string]any{"legacy_browser": true}, 1},
		{"unset", map[string]any{"legacy_browser": false}, -1},
		{"no attr", map[string]any{}, -1},
	}
	backing := toulmin.Backing{toulmin.InSpec{Name: "legacy-browser", Path: []string{"attributes", "legacy_browser"}}}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("attributes", tt.attr)
			got, _ := IsLegacyBrowser(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
