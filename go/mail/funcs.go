//ff:type feature=mail type=model
//ff:what Funcs — the mail package's TANGO-callable functions (SendEmail, SendTemplateEmail, SendAccountMail, SendSecurityNotice)
package mail

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"SendEmail": {Fn: SendEmail, Usage: `
in:
  host: string
  port: int64
  username: string
  password: string
  from: string
  to: string
  subject: string
  body: string
`},
	"SendTemplateEmail": {Fn: SendTemplateEmail, Usage: `
in:
  to: string
  subject: string
  template-name: string
  data: any
`},
	"SendAccountMail": {Fn: SendAccountMail, Usage: `
in:
  to: string
  token: string
  subject: string
  link-path: string
  body: string
  purpose: string
  default-from: string
  default-base-url: string
out:
  accepted: bool
`},
	"SendSecurityNotice": {Fn: SendSecurityNotice, Usage: `
in:
  to: string
  subject: string
  body: string
  detail: string
  kind: string
  default-from: string
  default-base-url: string
`},
}
