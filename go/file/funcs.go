//ff:type feature=file type=model
//ff:what Funcs — the file package's TANGO-callable functions (Records, Upload, Download, Delete)
package file

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"Records": {Fn: Records, Usage: `
in:
  key: string
  format: string
  start: int64
  end: int64
  header: bool
out:
  result: any
`},
	"Upload": {Fn: Upload, Usage: `
in:
  key: string
  body: string
out:
  key: string
`},
	"Download": {Fn: Download, Usage: `
in:
  key: string
out:
  body: string
`},
	"Delete": {Fn: Delete, Usage: `
in:
  key: string
`},
}
