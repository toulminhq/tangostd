//ff:func feature=expression type=util control=selection
//ff:what isMember — "is in" membership of lhs in a string-list Spec, an array ([]any, []string) or a comma-list rhs
package expression

import "fmt"

// isMember mirrors tangdown's eval.isInVals and extends it to arrays: a missing
// or nil lhs is never a member; an rhs exposing StringList()
// (tangine.StringListSpec) or a []string is matched exactly against the lhs
// "%v" form; a []any (a TANGDOWN array literal) matches when one element equals
// lhs by the Equals rule; any other rhs is a comma-separated list in its "%v"
// form (items trimmed).
func isMember(lhs any, ok bool, rhs any) bool {
	if !ok || isNil(lhs) {
		return false
	}
	switch list := rhs.(type) {
	case interface{ StringList() []string }:
		return containsString(list.StringList(), fmt.Sprintf("%v", lhs))
	case []string:
		return containsString(list, fmt.Sprintf("%v", lhs))
	case []any:
		return containsEqual(lhs, list)
	default:
		return inCommaList(fmt.Sprintf("%v", lhs), fmt.Sprintf("%v", rhs))
	}
}
