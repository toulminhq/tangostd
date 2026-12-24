//ff:func feature=diagnostic type=util control=sequence
//ff:what Equal — 두 진단의 모든 필드가 같은가(Basis 때문에 ==를 쓸 수 없다)
package diagnostic

import "slices"

// Equal reports whether a and b have the same fields. Diagnostic holds a
// slice (Basis), so it is not comparable with ==.
func Equal(a, b Diagnostic) bool {
	return a.Pos == b.Pos && a.End == b.End && a.Phase == b.Phase && a.Level == b.Level && a.Code == b.Code &&
		a.Message == b.Message && a.Advice == b.Advice && a.OperationID == b.OperationID && slices.Equal(a.Basis, b.Basis)
}
