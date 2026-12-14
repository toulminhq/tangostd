//ff:func feature=price type=rule control=iteration dimension=1
//ff:what HasActivePromotion — rule: 할인 이름의 프로모션(promotions)이 활성이면 +1(근거 할인), 아니면 -1
package price

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HasActivePromotion is a rule: +1 with the discount as evidence when
// promotions holds an active promotion named like the discount, -1
// otherwise. The discount is a typed *DiscountSpec when one is attached
// (타입 Spec DiscountSpec로도 받는다), else the discount input. A missing or
// mistyped input is -1 with the input error as evidence.
func HasActivePromotion(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	db, err := discountArg(ctx, backing)
	if err != nil {
		return -1, err
	}
	promotions, err := toulmin.Arg[[]Promotion](ctx, backing, "promotions")
	if err != nil {
		return -1, err
	}
	for _, p := range promotions {
		if p.Name == db.Name && p.Active {
			return 1, db
		}
	}
	return -1, nil
}
