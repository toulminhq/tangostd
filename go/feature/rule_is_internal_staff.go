//ff:func feature=feature type=rule control=sequence
//ff:what IsInternalStaff — rule: 입력 internal 이 true 면 +1, 아니면 -1
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsInternalStaff is a rule: +1 when the input internal is true, -1
// otherwise. internal is optional — missing counts as false (evidence nil); a
// non-bool value is -1 with the input error as evidence. Flags wires it to
// the user's attributes: InSpec{Name: "internal", Path: []string{"attributes", "internal"}}.
func IsInternalStaff(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	internal, err := toulmin.OptArg[bool](ctx, backing, "internal")
	if err != nil {
		return -1, err
	}
	if !internal {
		return -1, nil
	}
	return 1, nil
}
