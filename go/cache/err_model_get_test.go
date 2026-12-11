//ff:func feature=cache type=util control=sequence
//ff:what errModel.Get — always fails, for the Get do's model-error branch
package cache

import (
	"context"
	"errors"
)

func (errModel) Get(context.Context, string, any) (bool, error) {
	return false, errors.New("cache down")
}
