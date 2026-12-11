//ff:func feature=expression type=util control=sequence
//ff:what compareNumeric — parses both sides' "%v" forms as finite float64 and applies a numeric operator
package expression

// compareNumeric parses lhs and rhs from their "%v" form as float64 (see
// numbers); if either does not parse or is NaN or infinite, it is false.
func compareNumeric(op string, lhs, rhs any) bool {
	fv, tv, ok := numbers(lhs, rhs)
	if !ok {
		return false
	}
	return numericOp(op, fv, tv)
}
