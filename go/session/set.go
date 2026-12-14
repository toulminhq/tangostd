//ff:func feature=session type=util control=sequence
//ff:what Set — do: stores key → value in the session model for ttl seconds
package session

import (
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// @func set
// @description 세션에 key-value를 저장한다

// Set is a do: it stores value under key in the package model (see Init)
// for ttl seconds. The model JSON-encodes the value. Inputs: key, value
// (string), ttl (int64 seconds). A missing or mistyped input, or a model
// failure, is returned as an error.
// Calling it before Init (no model configured) returns an error.
func Set(ctx toulmin.Context, backing toulmin.Backing) error {
	key, err := toulmin.Arg[string](ctx, backing, "key")
	if err != nil {
		return err
	}
	value, err := toulmin.Arg[string](ctx, backing, "value")
	if err != nil {
		return err
	}
	ttl, err := toulmin.Arg[int64](ctx, backing, "ttl")
	if err != nil {
		return err
	}
	model, err := requireModel()
	if err != nil {
		return err
	}
	return model.Set(toulmin.GoContext(ctx), key, value, time.Duration(ttl)*time.Second)
}
