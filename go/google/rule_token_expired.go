//ff:func feature=google type=rule control=sequence
//ff:what tokenExpired — counter: 읽힌 exp 가 맥락의 now 이하면 +1(근거 오류). exp 가 안 읽히면 invalidExp 몫이라 -1
package google

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// tokenExpired rebuts googleVouches when exp is at or before now (Unix
// seconds in the context). An unparsable exp is invalidExp's to report.
func tokenExpired(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	exp, ok := claimsExp(ctx)
	now, _ := ctx.Get("now")
	if !ok || now.(int64) < exp {
		return -1, nil
	}
	return 1, errors.New("google: token expired")
}
