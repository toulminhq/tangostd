//ff:func feature=feature type=rule control=sequence
//ff:what IsLegacyBrowser — rule: 입력 legacy-browser 가 true 면 +1, 아니면 -1
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsLegacyBrowser is a rule: +1 when the input legacy-browser is true, -1
// otherwise. legacy-browser is optional — missing counts as false (evidence
// nil); a non-bool value is -1 with the input error as evidence. Flags wires
// it to the user's attributes:
// InSpec{Name: "legacy-browser", Path: []string{"attributes", "legacy_browser"}}.
func IsLegacyBrowser(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	legacy, err := toulmin.OptArg[bool](ctx, backing, "legacy-browser")
	if err != nil {
		return -1, err
	}
	if !legacy {
		return -1, nil
	}
	return 1, nil
}
