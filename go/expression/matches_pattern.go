//ff:func feature=expression type=rule control=sequence
//ff:what MatchesPattern — test a string against a Go regular expression
package expression

import (
	"regexp"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// MatchesPattern returns the matched text input as evidence. Invalid patterns
// and missing or mistyped arguments return an error as evidence.
func MatchesPattern(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	value, err := toulmin.Arg[string](ctx, backing, "value")
	if err != nil {
		return -1, err
	}
	pattern, err := toulmin.Arg[string](ctx, backing, "pattern")
	if err != nil {
		return -1, err
	}
	match, err := regexp.MatchString(pattern, value)
	if err != nil {
		return -1, err
	}
	if match {
		return 1, value
	}
	return -1, value
}
