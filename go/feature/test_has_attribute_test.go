//ff:func feature=feature type=rule control=iteration dimension=1
//ff:what TestHasAttribute — tests HasAttribute reading attributes through an InSpec ctx path, criterion as AttributeSpec
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasAttribute(t *testing.T) {
	tests := []struct {
		name string
		attr map[string]any
		key  string
		val  any
		want float64
	}{
		{"match", map[string]any{"plan": "pro"}, "plan", "pro", 1},
		{"mismatch", map[string]any{"plan": "free"}, "plan", "pro", -1},
		{"missing", map[string]any{}, "plan", "pro", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("attributes", tt.attr)
			backing := toulmin.Backing{toulmin.InSpec{Name: "attributes", Path: []string{"attributes"}}, &AttributeSpec{Key: tt.key, Value: tt.val}}
			got, _ := HasAttribute(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
