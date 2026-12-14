//ff:func feature=price type=rule control=sequence
//ff:what TestHasActivePromotion_Branches — covers missing discount and promotions type-assertion failure branches of HasActivePromotion
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasActivePromotion_Branches(t *testing.T) {
	promos := toulmin.InSpec{Name: "promotions", Path: []string{"promotions"}}

	t.Run("no discount spec or input", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("promotions", []Promotion{{Name: "blackfriday", Active: true}})

		got, evidence := HasActivePromotion(ctx, toulmin.Backing{promos})
		if got != -1 {
			t.Errorf("expected -1 without a discount, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected error evidence, got %v", evidence)
		}
	})

	t.Run("promotions wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("promotions", "not-a-slice")

		db := &DiscountSpec{Name: "blackfriday", Fixed: 5000}
		got, _ := HasActivePromotion(ctx, toulmin.Backing{promos, db})
		if got != -1 {
			t.Errorf("expected -1 when promotions is not a []Promotion, got %v", got)
		}
	})

	t.Run("promotions unset", func(t *testing.T) {
		ctx := toulmin.NewContext()

		db := &DiscountSpec{Name: "blackfriday", Fixed: 5000}
		got, _ := HasActivePromotion(ctx, toulmin.Backing{promos, db})
		if got != -1 {
			t.Errorf("expected -1 when promotions is unset, got %v", got)
		}
	})
}
