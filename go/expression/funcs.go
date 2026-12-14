//ff:type feature=expression type=model
//ff:what Funcs — the expression package's TANGO-callable functions (tango comparison and boolean conditions)
package expression

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"CollectJudgment": {Fn: CollectJudgment, Usage: `
in:
  name: string
  graphs: any
  ground: any
  collect: any
`},
	"Each": {Fn: Each, Usage: `
in:
  items: any
  do: any
`},
	"MatchesPattern": {Fn: MatchesPattern, Usage: `
in:
  value: string
  pattern: string
`},
	"CountExceeds": {Fn: CountExceeds, Usage: `
in:
  value: any
  max: int64
`},
	"HasDuplicates": {Fn: HasDuplicates, Usage: `
in:
  list: any
`},
	"HasKey": {Fn: HasKey, Usage: `
in:
  value: any
  key: string
`},
	"IsEmpty": {Fn: IsEmpty, Usage: `
in:
  value: any
`},
	"IsNotEmpty": {Fn: IsNotEmpty, Usage: `
in:
  value: any
`},
	"Equals": {Fn: Equals, Usage: `
in:
  value: any
  target: any
`},
	"NotEquals": {Fn: NotEquals, Usage: `
in:
  value: any
  target: any
`},
	"EqualsIgnoreCase": {Fn: EqualsIgnoreCase, Usage: `
in:
  value: any
  target: any
`},
	"NotEqualsIgnoreCase": {Fn: NotEqualsIgnoreCase, Usage: `
in:
  value: any
  target: any
`},
	"IsIn": {Fn: IsIn, Usage: `
in:
  value: any
  list: any
`},
	"IsNotIn": {Fn: IsNotIn, Usage: `
in:
  value: any
  list: any
`},
	"IsGreaterThan": {Fn: IsGreaterThan, Usage: `
in:
  value: any
  target: any
`},
	"IsNotGreaterThan": {Fn: IsNotGreaterThan, Usage: `
in:
  value: any
  target: any
`},
	"IsLessThan": {Fn: IsLessThan, Usage: `
in:
  value: any
  target: any
`},
	"IsNotLessThan": {Fn: IsNotLessThan, Usage: `
in:
  value: any
  target: any
`},
	"IsAtLeast": {Fn: IsAtLeast, Usage: `
in:
  value: any
  target: any
`},
	"IsNotAtLeast": {Fn: IsNotAtLeast, Usage: `
in:
  value: any
  target: any
`},
	"IsAtMost": {Fn: IsAtMost, Usage: `
in:
  value: any
  target: any
`},
	"IsNotAtMost": {Fn: IsNotAtMost, Usage: `
in:
  value: any
  target: any
`},
	"IsTrue": {Fn: IsTrue, Usage: `
in:
  value: any
`},
	"IsNotTrue": {Fn: IsNotTrue, Usage: `
in:
  value: any
`},
}
