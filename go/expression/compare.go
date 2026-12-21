//ff:func feature=expression type=util control=selection
//ff:what compare — applies one of the eight tangdown comparison operators (plus equals ignoring case) to (lhs, ok) and rhs
package expression

import (
	"fmt"
	"strings"
)

// compare applies a tangdown comparison operator: both sides are compared in
// their fmt "%v" string form, and a no-value lhs (ok=false) satisfies only
// "is empty". A nil side (untyped or a typed nil pointer, map or slice) is
// empty and equals nothing, not even another nil, so a missing owner never
// equals a missing user and the string "<nil>" never equals a nil. An empty
// slice or map is empty too. "equals ignoring case" is not a tangdown operator:
// it is "equals" with strings.EqualFold (EqualsIgnoreCase). An unknown
// operator is false.
func compare(op string, lhs any, ok bool, rhs any) bool {
	switch op {
	case "is empty":
		return !ok || isEmptyValue(lhs)
	case "is not empty":
		return ok && !isEmptyValue(lhs)
	case "equals":
		return ok && !isNil(lhs) && !isNil(rhs) && fmt.Sprintf("%v", lhs) == fmt.Sprintf("%v", rhs)
	case "equals ignoring case":
		return ok && !isNil(lhs) && !isNil(rhs) && strings.EqualFold(fmt.Sprintf("%v", lhs), fmt.Sprintf("%v", rhs))
	case "is in":
		return isMember(lhs, ok, rhs)
	case "is greater than", "is less than", "is at most", "is at least":
		return ok && compareNumeric(op, lhs, rhs)
	default:
		return false
	}
}
