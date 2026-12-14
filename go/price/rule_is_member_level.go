//ff:func feature=price type=rule control=sequence
//ff:what IsMemberLevel — rule: 멤버십(membership)이 기준 등급과 같으면 +1(근거 할인), 아니면 -1
package price

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsMemberLevel is a rule: +1 with the level's discount as evidence when
// membership is non-empty and equals the wanted level, -1 otherwise. The
// level and discount are a typed *MemberSpec's Level and Discount when one
// is attached (타입 Spec MemberSpec로도 받는다), else the level input and
// the optional discount input. A missing or mistyped input is -1 with the
// input error as evidence.
func IsMemberLevel(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	membership, err := toulmin.Arg[string](ctx, backing, "membership")
	if err != nil {
		return -1, err
	}
	var level string
	var discount *DiscountSpec
	if mb, ok := backing.Find("MemberSpec").(*MemberSpec); ok {
		level, discount = mb.Level, mb.Discount
	} else if level, err = toulmin.Arg[string](ctx, backing, "level"); err != nil {
		return -1, err
	} else if discount, err = toulmin.OptArg[*DiscountSpec](ctx, backing, "discount"); err != nil {
		return -1, err
	}
	if membership == "" || membership != level {
		return -1, nil
	}
	return 1, discount
}
