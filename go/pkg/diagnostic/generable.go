//ff:func feature=diagnostic type=rule control=iteration dimension=1
//ff:what Generable — check 수준 진단이 하나도 없으면 생성할 수 있다(lint는 막지 않는다)
package diagnostic

// Generable reports whether no diagnostic is check-level. Lint never
// blocks generation.
func Generable(diags []Diagnostic) bool {
	for _, d := range diags {
		if d.Level == LevelCheck {
			return false
		}
	}
	return true
}
