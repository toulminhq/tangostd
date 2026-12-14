//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestIsAlreadyDiscounted — tests IsAlreadyDiscounted rule
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsAlreadyDiscounted(t *testing.T) {
	meta := toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Path: []string{"requestMetadata"}}}
	tests := []struct {
		name string
		meta map[string]any
		want float64
	}{
		{"discounted", map[string]any{"discounted": true}, 1},
		{"not discounted", map[string]any{}, -1},
		{"nil meta", nil, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("requestMetadata", tt.meta)
			got, _ := IsAlreadyDiscounted(ctx, meta)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
