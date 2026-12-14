//ff:func feature=moderate type=rule control=sequence
//ff:what IsAdultChannel — rule: 입력 age-gated 가 true 면 +1, 아니면 -1
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsAdultChannel is a rule: +1 when the input age-gated is true, -1
// otherwise. age-gated is optional — missing counts as false (evidence nil);
// a non-bool value is -1 with the input error as evidence. With Moderator,
// bind it to the channel: InSpec{Name: "age-gated", Path: []string{"channel", "AgeGated"}}.
func IsAdultChannel(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	gated, err := toulmin.OptArg[bool](ctx, backing, "age-gated")
	if err != nil {
		return -1, err
	}
	if !gated {
		return -1, nil
	}
	return 1, nil
}
