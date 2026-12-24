//ff:type feature=diagnostic type=model
//ff:what Level — 진단 수준(check는 생성을 막고 lint는 막지 않는다)
package diagnostic

// Level is the severity of a diagnostic. Check stops generation: the
// generated code would not build or would not behave as declared. Lint is
// advice and never stops generation.
//
// Legacy levels map one-to-one: ERROR is check, WARNING is lint.
type Level string

// Diagnostic levels.
const (
	LevelCheck Level = "check"
	LevelLint  Level = "lint"
)
