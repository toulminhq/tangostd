//ff:type feature=errors type=model
//ff:what Funcs — the errors package's TANGDOWN-callable functions (Response)
package errors

import "github.com/tangine/tangine/go/pkg/tangine"

// Funcs lists the functions TANGDOWN documents may call from this package.
var Funcs = tangine.Registry{
	"Response": {Fn: Response, Usage: `
in:
  code: int64
  message: string
`},
}
