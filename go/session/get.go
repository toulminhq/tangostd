//ff:func feature=session type=util control=sequence
//ff:what Get — report session presence separately from its string value.
package session

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Get writes found=false and an empty value for missing and expired keys.
// A stored empty string is present. Backend and decode errors stop the flow.
func Get(ctx toulmin.Context, backing toulmin.Backing) error {
	key, err := toulmin.Arg[string](ctx, backing, "key")
	if err != nil {
		return err
	}
	model, err := requireModel()
	if err != nil {
		return err
	}
	var value string
	found, err := model.Get(toulmin.GoContext(ctx), key, &value)
	if err != nil {
		return err
	}
	if err := backing.Set(ctx, "found", found); err != nil {
		return err
	}
	if !found {
		value = ""
	}
	return backing.Set(ctx, "value", value)
}
