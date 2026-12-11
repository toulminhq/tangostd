//ff:type feature=config type=model
//ff:what Funcs — the config package has no TANGO-callable functions (env helpers stay Go API)
package config

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs is empty: Get and MustGet read process environment variables for
// hand-written boot code. Infrastructure settings are not workflow inputs,
// so they are not exposed to TANGO documents.
var Funcs = toulmin.Registry{}
