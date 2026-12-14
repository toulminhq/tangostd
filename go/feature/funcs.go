//ff:type feature=feature type=model
//ff:what Funcs — the feature package's TANGO-callable rules (IsBetaUser, IsRegion, ...)
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
// Criteria inputs (region, key/value, percentage) may also arrive as the
// typed Backing RegionSpec, AttributeSpec and PercentageSpec.
var Funcs = toulmin.Registry{
	"IsBetaUser": {Fn: IsBetaUser, Usage: `
in:
  beta: bool
`},
	"IsInternalStaff": {Fn: IsInternalStaff, Usage: `
in:
  internal: bool
`},
	"IsRegion": {Fn: IsRegion, Usage: `
in:
  user-region: string
  region: string
`},
	"HasAttribute": {Fn: HasAttribute, Usage: `
in:
  attributes: map[string]any
  key: string
  value: any
`},
	"IsLegacyBrowser": {Fn: IsLegacyBrowser, Usage: `
in:
  legacy-browser: bool
`},
	"IsUserInPercentage": {Fn: IsUserInPercentage, Usage: `
in:
  user-id: string
  percentage: float64
`},
}
