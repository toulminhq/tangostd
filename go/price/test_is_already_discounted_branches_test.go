//ff:func feature=price type=rule control=sequence
//ff:what TestIsAlreadyDiscounted_Branches — covers requestMetadata type-assertion failure branch of IsAlreadyDiscounted
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsAlreadyDiscounted_Branches(t *testing.T) {
	meta := toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Path: []string{"requestMetadata"}}}

	t.Run("metadata wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("requestMetadata", "not-a-map")

		got, evidence := IsAlreadyDiscounted(ctx, meta)
		if got != -1 {
			t.Errorf("expected -1 when requestMetadata is not a map[string]any, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected error evidence, got %v", evidence)
		}
	})

	t.Run("metadata unset", func(t *testing.T) {
		ctx := toulmin.NewContext()

		got, _ := IsAlreadyDiscounted(ctx, meta)
		if got != -1 {
			t.Errorf("expected -1 when requestMetadata is unset, got %v", got)
		}
	})

	t.Run("discounted wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("requestMetadata", map[string]any{"discounted": "yes"})

		got, _ := IsAlreadyDiscounted(ctx, meta)
		if got != -1 {
			t.Errorf("expected -1 when discounted field is not a bool, got %v", got)
		}
	})
}
