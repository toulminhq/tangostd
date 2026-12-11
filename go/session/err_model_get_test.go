//ff:func feature=session type=util control=sequence
//ff:what errModel.Get — always fails, for the Get do's model-error branch
package session

import (
	"context"
	"errors"
)

func (errModel) Get(context.Context, string, any) (bool, error) {
	return false, errors.New("session down")
}
