//ff:func feature=expression type=util control=iteration dimension=1
//ff:what inCommaList — reports whether lhs equals any non-empty comma-separated, space-trimmed item of rhs
package expression

import "strings"

// inCommaList mirrors tangdown's eval.compareIn: lhs is a member when it equals
// one of rhs's comma-separated items after trimming spaces. Empty items are
// skipped, so "" is not a member of "" or "a,,b".
func inCommaList(lhs, rhs string) bool {
	for _, item := range strings.Split(rhs, ",") {
		if item = strings.TrimSpace(item); item != "" && item == lhs {
			return true
		}
	}
	return false
}
