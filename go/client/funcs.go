//ff:type feature=client type=model
//ff:what Funcs — the client package's TANGO-callable functions (Describe)
package client

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"Describe": {Fn: Describe, Usage: `
in:
  ip: string
  user-agent: string
out:
  info: map[string]any
`},
}
