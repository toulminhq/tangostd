//ff:func feature=diagnostic type=util control=sequence
//ff:what Diagnostic.String — "file:line:col: CODE [level]: message" 꼴로 쓴다
package diagnostic

import "fmt"

// String renders the diagnostic as "file:line:col: CODE [level]: message".
// Unknown line or column print as 0. Phase, Advice, Basis and OperationID
// are left to the report formatter.
func (d Diagnostic) String() string {
	return fmt.Sprintf("%s:%d:%d: %s [%s]: %s", d.File, d.Line, d.Col, d.Code, d.Level, d.Message)
}
