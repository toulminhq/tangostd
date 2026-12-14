//ff:func feature=google type=rule control=sequence
//ff:what missingIdentity — counter: sub 가 비었거나 email 에 로컬 부분·도메인이 없거나 255바이트를 넘으면 +1(근거 오류)
package google

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// missingIdentity rebuts googleVouches when sub and email do not make an
// identity (identityParts).
func missingIdentity(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	if _, _, _, ok := identityParts(claimsFact(ctx, "sub"), claimsFact(ctx, "email")); ok {
		return -1, nil
	}
	return 1, errors.New("google: missing subject or email")
}
