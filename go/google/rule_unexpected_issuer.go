//ff:func feature=google type=rule control=sequence
//ff:what unexpectedIssuer — counter: iss 가 accounts.google.com(https:// 있거나 없거나)이 아니면 +1(근거 오류)
package google

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// unexpectedIssuer rebuts googleVouches when iss is neither
// "accounts.google.com" nor "https://accounts.google.com".
func unexpectedIssuer(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	if iss := claimsFact(ctx, "iss"); iss == "accounts.google.com" || iss == "https://accounts.google.com" {
		return -1, nil
	}
	return 1, errors.New("google: unexpected issuer")
}
