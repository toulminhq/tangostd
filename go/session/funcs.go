//ff:type feature=session type=model
//ff:what Funcs — the session package's TANGO-callable functions (Set, Get, Delete)
package session

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"Set": {Fn: Set, Usage: `
in:
  key: string
  value: string
  ttl: int64
`},
	"Get": {Fn: Get, Usage: `
in:
  key: string
out:
  found: bool
  value: string
`},
	"Delete": {Fn: Delete, Usage: `
in:
  key: string
`},
}
