//ff:func feature=diagnostic type=rule control=selection
//ff:what CodeLevel — 진단 코드의 종류 글자(P·V·L·C, 교차 코드는 V·L)가 요구하는 수준. 형식이 틀리면 false
package diagnostic

// CodeLevel returns the level the kind letter of code demands: P (parse),
// V (validate) and C (CLI) are LevelCheck, L (lint) is LevelLint. ok is
// false when code has neither the single-SSOT shape <two letters><P|V|L|C>-<three digits>
// nor the cross shape <four letters><V|L>-<three digits>.
func CodeLevel(code string) (level Level, ok bool) {
	m := codePattern.FindStringSubmatch(code)
	if m == nil {
		return "", false
	}
	switch m[1] + m[2] + m[3] {
	case "L":
		return LevelLint, true
	default:
		return LevelCheck, true
	}
}
