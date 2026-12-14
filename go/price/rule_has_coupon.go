//ff:func feature=price type=rule control=iteration dimension=1
//ff:what HasCoupon — rule: 기본가(base-price)가 최소 금액 이상인 쿠폰(coupons)이 있으면 +1(근거 할인), 아니면 -1
package price

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HasCoupon is a rule: +1 with the discount as evidence when some coupon's
// MinPrice is at or below base-price, -1 otherwise. The discount is a typed
// *DiscountSpec when one is attached (타입 Spec DiscountSpec로도 받는다),
// else the discount input. base-price may be float64, int64 (TANGO literal)
// or int. A missing or mistyped input is -1 with the input error as evidence.
func HasCoupon(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	db, err := discountArg(ctx, backing)
	if err != nil {
		return -1, err
	}
	bp, err := numArg(ctx, backing, "base-price")
	if err != nil {
		return -1, err
	}
	coupons, err := toulmin.Arg[[]Coupon](ctx, backing, "coupons")
	if err != nil {
		return -1, err
	}
	for _, c := range coupons {
		if bp >= c.MinPrice {
			return 1, db
		}
	}
	return -1, nil
}
