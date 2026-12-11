//ff:func feature=response type=util control=sequence
//ff:what addCookie — appends a Set-Cookie to the response, keeping everything else
package response

import (
	"net/http"
	"slices"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// addCookie appends c to the current Value's Cookies (copied, so an earlier
// Value read with From is not changed) and stores the Value.
func addCookie(ctx toulmin.Context, c *http.Cookie) {
	cur, _ := From(ctx)
	cur.Cookies = append(slices.Clone(cur.Cookies), c)
	ctx.Set(CtxKey, cur)
}
