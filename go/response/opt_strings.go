//ff:func feature=response type=util control=iteration dimension=1
//ff:what optStrings — reads optional string inputs by name (missing → "")
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// optStrings reads each named optional string input (toulmin.OptArg); the
// first input of another type is an error.
func optStrings(ctx toulmin.Context, specs toulmin.Specs, names ...string) (map[string]string, error) {
	out := make(map[string]string, len(names))
	for _, name := range names {
		v, err := toulmin.OptArg[string](ctx, specs, name)
		if err != nil {
			return nil, err
		}
		out[name] = v
	}
	return out, nil
}
