//ff:func feature=diagnostic type=rule control=sequence
//ff:what CheckCode — 진단 코드 형식(<SSOT 두 글자><P|V|L|C>-<세 자리> 또는 교차 <두 SSOT 네 글자><V|L>-<세 자리>)과 글자↔수준 일치를 검사
package diagnostic

import "fmt"

// CheckCode reports an error when code has neither the single-SSOT shape
// <SSOT two letters><P|V|L|C>-<three digits> nor the cross shape
// <two SSOTs' four letters><V|L>-<three digits>, or when its kind letter
// disagrees with level: P, V and C go with LevelCheck, L with LevelLint.
// Each SSOT and cross package runs it over all its codes in its tests.
func CheckCode(code string, level Level) error {
	want, ok := CodeLevel(code)
	if !ok {
		return fmt.Errorf("diagnostic code %q is not %s", code, codeShapes)
	}
	if want != level {
		return fmt.Errorf("diagnostic code %q needs level %s, got %q", code, want, level)
	}
	return nil
}
