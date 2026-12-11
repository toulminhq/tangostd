//ff:func feature=response type=util control=sequence
//ff:what From — reads the Value the response dos built in ctx["response"]
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// From returns the Value kept under ctx["response"]. ok is false (and the
// Value zero) when no response do ran or the key holds something else.
func From(ctx toulmin.Context) (Value, bool) {
	v, _ := ctx.Get(CtxKey)
	r, ok := v.(Value)
	return r, ok
}
