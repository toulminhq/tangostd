//ff:type feature=google type=model
//ff:what Funcs — the google package's TANGO-callable functions (FetchTokeninfo, ValidateClaims)
package google

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"FetchTokeninfo": {Fn: FetchTokeninfo, Usage: `
in:
  id-token: string
  base-url-env: string
out:
  tokeninfo: map[string]any
`},
	"ValidateClaims": {Fn: ValidateClaims, Usage: `
in:
  tokeninfo: map[string]any
  client-id-env: string
out:
  google: map[string]any
`},
}
