//ff:type feature=diagnostic type=model
//ff:what Diagnostic action for named TANGO judgments
package diagnostic

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

var Funcs = toulmin.Registry{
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
