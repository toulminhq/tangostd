//ff:func feature=response type=util control=sequence
//ff:what optBool — reads an optional bool input, def when it is missing
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// optBool reads the bool input name; a missing input (or absent ctx path)
// gives def, a nil value false, another type an error.
func optBool(ctx toulmin.Context, specs toulmin.Specs, name string, def bool) (bool, error) {
	if _, ok := specs.Get(ctx, name); !ok {
		return def, nil
	}
	return toulmin.OptArg[bool](ctx, specs, name)
}
