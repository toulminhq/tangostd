//ff:type feature=authz type=model
//ff:what Funcs — the authz package's TANGO-callable functions (Check)
package authz

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"Check": {Fn: Check, Usage: `
in:
  action: string
  resource: string
  resource-id: string
  claim: any
  owners: map[string]map[string]any
`},
}
