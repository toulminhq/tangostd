//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestHasCoupon — tests HasCoupon rule
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasCoupon(t *testing.T) {
	db := &DiscountSpec{Name: "SAVE30", Rate: 0.3}
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "base-price", Path: []string{"basePrice"}},
		toulmin.InSpec{Name: "coupons", Path: []string{"coupons"}},
		db,
	}
	tests := []struct {
		name    string
		base    float64
		coupons []Coupon
		want    float64
	}{
		{"has coupon, meets min", 10000, []Coupon{{Code: "SAVE30", MinPrice: 5000}}, 1},
		{"has coupon, under min", 3000, []Coupon{{Code: "SAVE30", MinPrice: 5000}}, -1},
		{"no coupons", 10000, nil, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("basePrice", tt.base)
			ctx.Set("coupons", tt.coupons)
			got, _ := HasCoupon(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
