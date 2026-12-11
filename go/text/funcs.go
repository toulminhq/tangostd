//ff:type feature=text type=model
//ff:what Funcs — the text package's TANGO-callable functions (GenerateSlug, SanitizeHTML, TruncateText)
package text

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
var Funcs = toulmin.Registry{
	"GenerateSlug": {Fn: GenerateSlug, Usage: `
in:
  text: string
out:
  slug: string
`},
	"SanitizeHTML": {Fn: SanitizeHTML, Usage: `
in:
  html: string
out:
  sanitized: string
`},
	"TruncateText": {Fn: TruncateText, Usage: `
in:
  text: string
  max-length: int64
  suffix: string
out:
  truncated: string
`},
}
