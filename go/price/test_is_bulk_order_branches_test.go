//ff:func feature=price type=rule control=sequence
//ff:what TestIsBulkOrder_Branches — covers missing minimum and quantity type-assertion failure branches of IsBulkOrder
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsBulkOrder_Branches(t *testing.T) {
	qty := toulmin.InSpec{Name: "quantity", Path: []string{"quantity"}}

	t.Run("no bulk spec or min-quantity input", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("quantity", 100)

		got, evidence := IsBulkOrder(ctx, toulmin.Backing{qty})
		if got != -1 {
			t.Errorf("expected -1 without a minimum, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected error evidence, got %v", evidence)
		}
	})

	t.Run("quantity wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("quantity", "not-an-int")

		got, _ := IsBulkOrder(ctx, toulmin.Backing{qty, &BulkOrderSpec{MinQuantity: 50}})
		if got != -1 {
			t.Errorf("expected -1 when quantity is not a number, got %v", got)
		}
	})

	t.Run("quantity unset", func(t *testing.T) {
		ctx := toulmin.NewContext()

		got, _ := IsBulkOrder(ctx, toulmin.Backing{qty, &BulkOrderSpec{MinQuantity: 50}})
		if got != -1 {
			t.Errorf("expected -1 when quantity is unset, got %v", got)
		}
	})
}
