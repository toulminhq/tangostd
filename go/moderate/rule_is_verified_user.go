//ff:func feature=moderate type=rule control=sequence
//ff:what IsVerifiedUser — rule: 입력 verified 가 true 면 +1, 아니면 -1
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsVerifiedUser is a rule: +1 when the input verified is true, -1
// otherwise. verified is optional — missing counts as false (evidence nil); a
// non-bool value is -1 with the input error as evidence. With Moderator, bind
// it to the author: InSpec{Name: "verified", Path: []string{"author", "Verified"}}.
func IsVerifiedUser(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	verified, err := toulmin.OptArg[bool](ctx, backing, "verified")
	if err != nil {
		return -1, err
	}
	if !verified {
		return -1, nil
	}
	return 1, nil
}
