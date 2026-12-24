//ff:type feature=diagnostic type=model
//ff:what Diagnostic action for named TANGDOWN judgments
package diagnostic

import "github.com/tangine/tangine/go/pkg/tangine"

var Funcs = tangine.Registry{
	"Report": {Fn: Report, Usage: `
in:
  format: any
  findings: any
  level: any
out:
  count: any
`},
	"Begin": {Fn: Begin, Usage: `
in:
  catalog: any
out:
  codes: any
  findings: any
`},
	"FromJudgment": {Fn: FromJudgment, Usage: `
in:
  result: any
  code: string
  catalog: any
  subject: string
  facts: any
  items: any
  findings: any
`},
}
