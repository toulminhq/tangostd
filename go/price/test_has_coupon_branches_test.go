//ff:func feature=price type=rule control=sequence
//ff:what TestHasCoupon_Branches — covers missing discount, basePrice type-assertion failure, and coupons type-assertion failure branches of HasCoupon
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasCoupon_Branches(t *testing.T) {
	base := toulmin.InSpec{Name: "base-price", Path: []string{"basePrice"}}
	coupons := toulmin.InSpec{Name: "coupons", Path: []string{"coupons"}}
	db := &DiscountSpec{Name: "SAVE30", Rate: 0.3}

	t.Run("no discount spec or input", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("basePrice", 10000.0)
		ctx.Set("coupons", []Coupon{{Code: "SAVE30", MinPrice: 5000}})

		got, evidence := HasCoupon(ctx, toulmin.Backing{base, coupons})
		if got != -1 {
			t.Errorf("expected -1 without a discount, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected error evidence, got %v", evidence)
		}
	})

	t.Run("base price wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("basePrice", "not-a-float")
		ctx.Set("coupons", []Coupon{{Code: "SAVE30", MinPrice: 5000}})

		got, _ := HasCoupon(ctx, toulmin.Backing{base, coupons, db})
		if got != -1 {
			t.Errorf("expected -1 when basePrice is not a number, got %v", got)
		}
	})

	t.Run("coupons wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("basePrice", 10000.0)
		ctx.Set("coupons", "not-a-slice")

		got, _ := HasCoupon(ctx, toulmin.Backing{base, coupons, db})
		if got != -1 {
			t.Errorf("expected -1 when coupons is not a []Coupon, got %v", got)
		}
	})

	t.Run("base price unset", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("coupons", []Coupon{{Code: "SAVE30", MinPrice: 5000}})

		got, _ := HasCoupon(ctx, toulmin.Backing{base, coupons, db})
		if got != -1 {
			t.Errorf("expected -1 when basePrice is unset, got %v", got)
		}
	})
}
