//ff:type feature=diagnostic type=model
//ff:what CodeInfo — codes.yaml 항목 하나(코드, 상수 이름, 요약, 레거시 이름, 설명, 예시, 고치는 법, 은퇴, 규칙 메타: 불변식·경로 이유·면제·우선순위·근거). 수준은 코드 글자에서 나온다
package diagnostic

// CodeInfo is one entry of a package's codes.yaml, the single source of
// its diagnostic codes. The yongl CLI prints it (codes, explain) and
// GenerateCodes turns the live entries into Go constants.
//
// Level is not written in the YAML: ParseCodes derives it from the kind
// letter of Code (CodeLevel). Name is the Go constant; ParseCodes fills
// the default "Code" + Code without '-' (CodeFTV006). A retired code keeps
// its number so it is never reused, and gets no constant.
//
// A package whose codes are rules may also write the rule metadata
// (invariant, why, except, supersedes, basis) in the same entry, so that
// codes.yaml is the only source of what is known about each rule. This
// package only reads and holds those values.
type CodeInfo struct {
	Code    string  `yaml:"code"`    // e.g. FTP-002
	Name    string  `yaml:"name"`    // Go constant name
	Level   Level   `yaml:"-"`       // from CodeLevel(Code)
	Summary string  `yaml:"summary"` // one line: what the code reports; required unless retired
	Legacy  string  `yaml:"legacy"`  // legacy code or rule name(s); "" when new
	Explain string  `yaml:"explain"` // longer explanation; "" when not written
	Example Example `yaml:"example"` // inputs before and after the fix; empty when not written
	Fix     string  `yaml:"fix"`     // how to fix it; "" when not written
	Retired bool    `yaml:"retired"` // number kept, never reused, no constant

	// Rule metadata, read and kept as written; the package owning the
	// rules gives it meaning. All optional.
	Invariant  string   `yaml:"invariant"`  // invariant the rule rebuts; "" when not written
	Why        string   `yaml:"why"`        // why the judgment path (simple / graph); "" when not written
	Except     []string `yaml:"except"`     // exemption conditions that defeat the rule
	Supersedes []string `yaml:"supersedes"` // codes the rule hides while it stands
	Basis      string   `yaml:"basis"`      // why the rule exists; "" when not written
}
