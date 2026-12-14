//ff:func feature=google type=rule control=sequence
//ff:what invalidExp — counter: exp 가 Unix 초 정수로 읽히지 않으면 +1(근거 오류)
package google

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// invalidExp rebuts googleVouches when the exp claim is not an integer.
func invalidExp(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	if _, ok := claimsExp(ctx); ok {
		return -1, nil
	}
	return 1, errors.New("google: invalid exp")
}
