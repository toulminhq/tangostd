//ff:func feature=moderate type=rule control=sequence
//ff:what IsEducational — rule: 입력 channel-type 이 "education" 이면 +1, 아니면 -1
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsEducational is a rule: +1 when the input channel-type is "education", -1
// otherwise. A missing or non-string channel-type is -1 with the input error
// as evidence. With Moderator, bind it to the channel:
// InSpec{Name: "channel-type", Path: []string{"channel", "Type"}}.
func IsEducational(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	return matchesInput(ctx, backing, toulmin.Arg[string], "channel-type", "education")
}
