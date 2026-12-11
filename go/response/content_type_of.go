//ff:func feature=response type=util control=sequence
//ff:what contentTypeOf — media type by file name extension, else application/octet-stream
package response

import (
	"mime"
	"path/filepath"
)

// contentTypeOf returns the media type registered for name's extension, or
// application/octet-stream when there is none.
func contentTypeOf(name string) string {
	if t := mime.TypeByExtension(filepath.Ext(name)); t != "" {
		return t
	}
	return "application/octet-stream"
}
