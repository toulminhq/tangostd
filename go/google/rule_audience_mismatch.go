//ff:func feature=google type=rule control=sequence
//ff:what audienceMismatch — counter: aud 가 클라이언트 ID 와 다르면 +1(근거 오류)
package google

import (
	"errors"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// audienceMismatch rebuts googleVouches when the aud claim is not the
// client ID in the context: a token minted for another app.
func audienceMismatch(ctx toulmin.Context, _ toulmin.Backing) (float64, any) {
	id, _ := ctx.Get("client-id")
	if claimsFact(ctx, "aud") == id {
		return -1, nil
	}
	return 1, errors.New("google: audience mismatch")
}
