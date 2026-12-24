//ff:type feature=diagnostic type=model
//ff:what Diagnostic — 모든 SSOT가 쓰는 진단 하나(위치·단계·수준·코드·문구·조언·근거·operationId)
package diagnostic

// Diagnostic reports one problem found in an SSOT. Parsers and checkers
// collect them in a []Diagnostic and keep going instead of stopping at the
// first error.
//
// Code is the rule ID, <SSOT two letters><P|V|L|C>-<three digits> (see
// CheckCode); the constants stay in the package that owns the SSOT.
// Message says what is wrong and does not repeat Code. Level decides
// generation: one LevelCheck diagnostic stops it (see Generable),
// LevelLint never does.
//
// End is the exclusive end of the problem's source range (File unset) when
// the producer knows it — tangdown's diagnostics and the TANGDOWN profile rules —
// and zero otherwise.
//
// Phase, Advice and OperationID keep their legacy meaning; packages that
// do not know them leave them empty. Basis carries the judgment trace of
// a rule (which exceptions were considered and did not hold); simple
// rules leave it empty.
type Diagnostic struct {
	Pos
	End         Pos    // where the problem ends (exclusive, Line and Col only); zero when the producer does not say
	Phase       Phase  // parse, validate; empty when the producer does not say
	Level       Level  // check stops generation, lint does not
	Code        string // rule ID, e.g. FTP-001, MFV-012, CSL-001
	Message     string // what is wrong
	Advice      string // how to fix it; hidden when empty
	Basis       []string
	OperationID string // cross-layer rules set this; empty for single-layer rules
}
