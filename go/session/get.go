//ff:func feature=session type=util control=sequence
//ff:what Get — do: reads key from the session model and writes it to out value; a missing session is 404
package session

import (
	toulminerrors "github.com/toulminhq/tangostd/go/errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func get
// @description 세션에서 key로 value를 조회한다
// @error 404

// Get is a do: it reads key from the package model (see Init) and writes the
// stored string, decoded back from the model's JSON, to the output value. A
// missing or expired key is a 404 *errors.ServiceError (code "not_found")
// and writes nothing. A missing or mistyped input, a stored value that is
// not a string, or a model failure is returned as an error.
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
	if err != nil {
		return err
	}
	if !found {
		return toulminerrors.New(404, "not_found", "session not found")
	}
	return backing.Set(ctx, "value", value)
}
