//ff:func feature=price type=engine control=sequence
//ff:what TestPricerEvaluateDefeated — 반박·예외로 기각된 쿠폰은 추적에만 남고 독립 할인만 적용된다
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestPricerEvaluateDefeated(t *testing.T) {
	check := func(except bool) {
		g := toulmin.NewGraph("discount")
		coupon := g.Rule(HasCoupon).
			With(toulmin.InSpec{Name: "base-price", Path: []string{"basePrice"}}).
			With(toulmin.InSpec{Name: "coupons", Path: []string{"coupons"}}).
			With(&DiscountSpec{Name: "coupon", Rate: 0.1})
		member := &DiscountSpec{Name: "member", Fixed: 1000}
		g.Rule(IsMemberLevel).
			With(toulmin.InSpec{Name: "membership", Path: []string{"membership"}}).
			With(&MemberSpec{Level: "basic", Discount: member})
		register := g.Counter
		if except {
			register = g.Except
		}
		register(IsAlreadyDiscounted).
			With(toulmin.InSpec{Name: "request-metadata", Path: []string{"requestMetadata"}}).
			Attacks(coupon)

		req := &PurchaseRequest{BasePrice: 100000, Metadata: map[string]any{"discounted": true}}
		ctx := &PriceContext{Coupons: []Coupon{{Code: "A"}}, Membership: "basic"}
		got, err := NewPricer(g, nil).Evaluate(req, ctx)
		if err != nil {
			t.Fatal(err)
		}
		if got.TotalDiscount != 1000 || got.FinalPrice != 99000 || len(got.AppliedDiscounts) != 1 || got.AppliedDiscounts[0] != member {
			t.Errorf("except=%v got %+v, want only the member discount", except, got)
		}
		if len(got.Trace) != 3 {
			t.Errorf("except=%v got %d trace entries, want coupon, attacker and member", except, len(got.Trace))
		}
	}
	check(true)
	check(false)
}
