//ff:type feature=response type=model
//ff:what Funcs — the response package's TANGO-callable functions (JSON, JSONStatus, NoContent, Redirect, File, Cookie, ClearCookie, Header)
package response

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package. JSON
// takes any input names (the `in:` wildcard): they are the response fields.
var Funcs = toulmin.Registry{
	"JSON": {Fn: JSON, Usage: `
in:
  "*": any
`},
	"JSONStatus": {Fn: JSONStatus, Usage: `
in:
  status: int64
  body: map[string]any
`},
	"NoContent": {Fn: NoContent},
	"Redirect": {Fn: Redirect, Usage: `
in:
  location: string
  status: int64
`},
	"File": {Fn: File, Usage: `
in:
  path: string
  content: string
  filename: string
  content-type: string
  disposition: string
`},
	"Cookie": {Fn: Cookie, Usage: `
in:
  name: string
  value: string
  max-age: int64
  path: string
  domain: string
  secure: bool
  http-only: bool
  same-site: string
`},
	"ClearCookie": {Fn: ClearCookie, Usage: `
in:
  name: string
  path: string
  domain: string
`},
	"Header": {Fn: Header, Usage: `
in:
  name: string
  value: string
`},
}
