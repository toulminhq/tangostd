//ff:func feature=policy type=util control=sequence
//ff:what scalarArg — 필수 입력을 문자열·json.Number·정수·실수로 읽어 비교 형태로 (nil 은 "", 다른 타입은 오류)
package policy

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// scalarArg reads the required input name and returns its scalarForm, so an
// ID compares by value whatever its Go type (int64 5 = "5" = json.Number
// "5"). A nil value gives "" — callers treat "" as never equal, so nil is a
// value here and the input is read with Backing.Get, not toulmin.Arg. A missing
// input, or a value that is not a string or number, is an error.
func scalarArg(ctx toulmin.Context, backing toulmin.Backing, name string) (string, error) {
	v, ok := backing.Get(ctx, name)
	if !ok {
		return "", fmt.Errorf("policy: missing input %q", name)
	}
	if v == nil {
		return "", nil
	}
	s, ok := scalarForm(v)
	if !ok {
		return "", fmt.Errorf("policy: input %q: want string or number, got %T", name, v)
	}
	return s, nil
}
