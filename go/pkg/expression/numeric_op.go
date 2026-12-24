//ff:func feature=expression type=util control=selection
//ff:what numericOp — compares two floats by a tangdown numeric operator
package expression

// numericOp mirrors tangdown's eval.numericOp; the default is "is at least" (>=).
func numericOp(op string, fv, tv float64) bool {
	switch op {
	case "is greater than":
		return fv > tv
	case "is less than":
		return fv < tv
	case "is at most":
		return fv <= tv
	default:
		return fv >= tv
	}
}
