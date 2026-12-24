//ff:func feature=expression type=util control=iteration dimension=1
//ff:what containsEqual — reports whether lhs equals one element of an array by the Equals rule ("%v" form)
package expression

// containsEqual reports whether lhs equals one of items under the same rule
// as Equals: both "%v" forms are the same (so int64(2) matches "2", and a nil
// element matches only a nil or "<nil>" lhs).
func containsEqual(lhs any, items []any) bool {
	for _, item := range items {
		if compare("equals", lhs, true, item) {
			return true
		}
	}
	return false
}
