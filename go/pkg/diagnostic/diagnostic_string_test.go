//ff:func feature=diagnostic type=test control=sequence
//ff:what Diagnostic.String — "file:line:col: CODE [level]: message", 모르는 줄·열은 0
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestDiagnosticString(t *testing.T) {
	d := diagnostic.Diagnostic{Pos: diagnostic.Pos{File: "manifest.yaml", Line: 4, Col: 7}, Code: "MFV-006", Level: diagnostic.LevelCheck, Message: "auth is required", Advice: "add backend.auth"}
	if got, want := d.String(), "manifest.yaml:4:7: MFV-006 [check]: auth is required"; got != want {
		t.Errorf("got %q, want %q", got, want)
	}
	d = diagnostic.Diagnostic{Pos: diagnostic.Pos{File: "t.hurl"}, Code: "HUP-001", Level: diagnostic.LevelCheck, Message: "file is not valid UTF-8"}
	if got, want := d.String(), "t.hurl:0:0: HUP-001 [check]: file is not valid UTF-8"; got != want {
		t.Errorf("got %q, want %q", got, want)
	}
}
