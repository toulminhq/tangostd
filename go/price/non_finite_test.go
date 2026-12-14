//ff:func feature=price type=util control=iteration dimension=1
//ff:what TestNonFinite — NaN·무한 수량·기본가는 대량 주문·쿠폰 조건을 채우지 않는다 (정상 값은 그대로)
package price

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNonFinite(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	disc := &DiscountSpec{Name: "SAVE", Rate: 0.1}
	coupons := []Coupon{{Code: "SAVE", MinPrice: 100}}
	cases := []struct {
		name    string
		rule    func(toulmin.Context, toulmin.Backing) (float64, any)
		backing toulmin.Backing
		want    float64
	}{
		{"IsBulkOrder +Inf", IsBulkOrder, toulmin.Backing{in("quantity", math.Inf(1)), in("min-quantity", int64(10))}, -1},
		{"IsBulkOrder ok", IsBulkOrder, toulmin.Backing{in("quantity", int64(10)), in("min-quantity", int64(10))}, 1},
		{"HasCoupon NaN base price", HasCoupon, toulmin.Backing{in("discount", disc), in("base-price", math.NaN()), in("coupons", coupons)}, -1},
		{"HasCoupon +Inf base price", HasCoupon, toulmin.Backing{in("discount", disc), in("base-price", math.Inf(1)), in("coupons", coupons)}, -1},
		{"HasCoupon ok", HasCoupon, toulmin.Backing{in("discount", disc), in("base-price", 200.0), in("coupons", coupons)}, 1},
	}
	for _, c := range cases {
		if v, _ := c.rule(ctx, c.backing); v != c.want {
			t.Errorf("%s: got %v, want %v", c.name, v, c.want)
		}
	}
}
