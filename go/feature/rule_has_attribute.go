//ff:func feature=feature type=rule control=sequence
//ff:what HasAttribute — rule: 입력 attributes 의 기준 키 값이 기준 값(AttributeSpec 또는 입력 key·value)과 같으면 +1, 아니면 -1
package feature

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// HasAttribute is a rule: +1 when attributes has key and attributes[key] ==
// value (sameAttr: same comparable type and equal; a slice or map never
// matches instead of panicking), -1 otherwise.
// key and value come from an *AttributeSpec anywhere in backing (TANGO 기준
// clause or Go .With); without one they are the inputs key and value (also
// accepted as the typed Spec AttributeSpec). A missing or mistyped input is
// -1 with the input error as evidence. value may be nil (it then matches an
// attribute present with a nil value), so it is read with Backing.Get.
func HasAttribute(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	attrs, err := toulmin.Arg[map[string]any](ctx, backing, "attributes")
	if err != nil {
		return -1, err
	}
	var key string
	var value any
	if as, ok := specOf[*AttributeSpec](backing); ok {
		key, value = as.Key, as.Value
	} else {
		if key, err = toulmin.Arg[string](ctx, backing, "key"); err != nil {
			return -1, err
		}
		var given bool
		if value, given = backing.Get(ctx, "value"); !given {
			return -1, fmt.Errorf("feature: missing input %q", "value")
		}
	}
	got, present := attrs[key]
	if !present || !sameAttr(got, value) {
		return -1, nil
	}
	return 1, nil
}
