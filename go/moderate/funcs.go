//ff:type feature=moderate type=model
//ff:what Funcs — the moderate package's TANGO-callable rules (IsVerifiedUser, ContainsSpam, ...)
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// Funcs lists the functions TANGO documents may call from this package.
// Criteria inputs (classifier, min-score, min-posts) may also arrive as the
// typed Backing ClassifierSpec, TrustScoreSpec and MinPostsSpec.
var Funcs = toulmin.Registry{
	"IsVerifiedUser": {Fn: IsVerifiedUser, Usage: `
in:
  verified: bool
`},
	"IsTrustedUser": {Fn: IsTrustedUser, Usage: `
in:
  trust-score: float64
  min-score: float64
`},
	"ContainsHateSpeech": {Fn: ContainsHateSpeech, Usage: `
in:
  body: string
  classifier: Classifier
`},
	"ContainsSpam": {Fn: ContainsSpam, Usage: `
in:
  body: string
  classifier: Classifier
`},
	"ContainsNSFW": {Fn: ContainsNSFW, Usage: `
in:
  body: string
  classifier: Classifier
`},
	"IsNewsContext": {Fn: IsNewsContext, Usage: `
in:
  channel-type: string
`},
	"IsEducational": {Fn: IsEducational, Usage: `
in:
  channel-type: string
`},
	"IsAdultChannel": {Fn: IsAdultChannel, Usage: `
in:
  age-gated: bool
`},
	"HasMinPosts": {Fn: HasMinPosts, Usage: `
in:
  post-count: int64
  min-posts: int64
`},
}
