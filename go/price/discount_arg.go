//ff:func feature=price type=util control=sequence
//ff:what discountArg — 할인 기준을 타입 Spec *DiscountSpec 또는 discount 입력에서 읽는다
package price

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// discountArg returns the attached typed *DiscountSpec, else the discount
// input. A missing, mistyped or nil discount input is an error.
func discountArg(ctx toulmin.Context, backing toulmin.Backing) (*DiscountSpec, error) {
	if db, ok := backing.Find("DiscountSpec").(*DiscountSpec); ok {
		return db, nil
	}
	db, err := toulmin.Arg[*DiscountSpec](ctx, backing, "discount")
	if err != nil {
		return nil, err
	}
	if db == nil {
		return nil, fmt.Errorf("price: input %q is nil", "discount")
	}
	return db, nil
}
