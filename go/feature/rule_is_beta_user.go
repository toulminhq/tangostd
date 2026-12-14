//ff:func feature=feature type=rule control=sequence
//ff:what IsBetaUser — rule: 입력 beta 가 true 면 +1, 아니면 -1
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsBetaUser is a rule: +1 when the input beta is true, -1 otherwise. beta is
// optional — missing counts as false (evidence nil); a non-bool value is -1
// with the input error as evidence. Flags wires it to the user's attributes:
// InSpec{Name: "beta", Path: []string{"attributes", "beta"}}.
func IsBetaUser(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	beta, err := toulmin.OptArg[bool](ctx, backing, "beta")
	if err != nil {
		return -1, err
	}
	if !beta {
		return -1, nil
	}
	return 1, nil
}
