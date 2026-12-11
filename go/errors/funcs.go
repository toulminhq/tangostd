//ff:type feature=errors type=model
//ff:what Funcs — the errors package's TANGO-callable functions (Response)
package errors

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"Response": {Fn: Response, Usage: `
in:
  code: int64
  message: string
`},
}
