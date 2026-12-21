//ff:func feature=expression type=rule control=sequence
//ff:what MatchesPattern — test a string against a Go regular expression
package expression

import (
	"regexp"

	"github.com/tangine/tangine/go/pkg/tangine"
)

// MatchesPattern returns the matched text input as evidence. Invalid patterns
// and missing or mistyped arguments return an error as evidence.
func MatchesPattern(ctx tangine.Context, backing tangine.Backing) (float64, any) {
	value, err := tangine.Arg[string](ctx, backing, "value")
	if err != nil {
		return -1, err
	}
	pattern, err := tangine.Arg[string](ctx, backing, "pattern")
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
