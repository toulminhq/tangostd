//ff:type feature=image type=model
//ff:what Funcs — the image package's TANGDOWN-callable functions (Thumbnail, OgImage)
package image

import "github.com/tangine/tangine/go/pkg/tangine"

// Funcs lists the functions TANGDOWN documents may call from this package.
var Funcs = tangine.Registry{
	"Thumbnail": {Fn: Thumbnail, Usage: `
in:
  data: "[]byte"
out:
  data: "[]byte"
`},
	"OgImage": {Fn: OgImage, Usage: `
in:
  data: "[]byte"
out:
  data: "[]byte"
`},
}
