//ff:func feature=google type=rule control=sequence
//ff:what emailNotVerified — counter: email-verified 가 정확히 "true" 가 아니면 +1(근거 오류)
package google

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// emailNotVerified rebuts googleVouches unless email-verified is exactly
// "true".
func emailNotVerified(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	if claimsFact(ctx, "email-verified") == "true" {
		return -1, nil
	}
	return 1, errors.New("google: email not verified")
}
