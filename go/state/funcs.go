//ff:type feature=state type=model
//ff:what Funcs — the state package's TANGO-callable functions (rules)
package state

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
// The criterion input expires-at is also accepted as the typed Spec
// ExpirySpec (see IsExpired). The states and IDs compared by IsCurrentState
// and IsOwner are any: a string, json.Number, integer or float, equal by
// value (int64 5 = "5" = json.Number "5").
var Funcs = toulmin.Registry{
	"IsCurrentState": {Fn: IsCurrentState, Usage: `
in:
  from: any
  current-state: any
`},
	"IsExpired": {Fn: IsExpired, Usage: `
in:
  expires-at: time.Time
`},
	"IsOwner": {Fn: IsOwner, Usage: `
in:
  user-id: any
  resource-owner-id: any
`},
}
