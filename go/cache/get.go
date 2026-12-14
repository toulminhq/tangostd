//ff:func feature=cache type=util control=sequence
//ff:what Get — do: reads key from the cache model and writes it to out value; a miss writes nothing
package cache

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// @func get
// @description 캐시에서 key로 value를 조회한다. 없거나 만료되면 value를 쓰지 않는다

// Get is a do: it reads key from the package model (see Init) and writes the
// stored string, decoded back from the model's JSON, to the output value. A
// missing or expired key is a cache miss, not an error: Get writes nothing,
// so a miss differs from a stored "". A later step that reads value with
// toulmin.Arg then fails; a document that must branch on a miss judges it
// with expression.IsEmpty. A missing or mistyped input, a stored value that
// is not a string, or a model failure is returned as an error.
// Calling it before Init (no model configured) returns an error.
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
	if err != nil || !found {
		return err
	}
	return backing.Set(ctx, "value", value)
}
