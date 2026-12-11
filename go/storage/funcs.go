//ff:type feature=storage type=model
//ff:what Funcs — the storage package's TANGO-callable functions (UploadFile, DeleteFile, PresignURL)
package storage

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"UploadFile": {Fn: UploadFile, Usage: `
in:
  bucket: string
  key: string
  data: "[]byte"
  content-type: string
  endpoint: string
  region: string
out:
  url: string
`},
	"DeleteFile": {Fn: DeleteFile, Usage: `
in:
  bucket: string
  key: string
  endpoint: string
  region: string
`},
	"PresignURL": {Fn: PresignURL, Usage: `
in:
  bucket: string
  key: string
  expires-in: int64
  endpoint: string
  region: string
out:
  url: string
`},
}
