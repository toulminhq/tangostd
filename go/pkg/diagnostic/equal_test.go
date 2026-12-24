//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what Equal — 필드 하나라도 다르면 다르다(Basis 포함)
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestEqual(t *testing.T) {
	base := diagnostic.Diagnostic{
		Pos: diagnostic.Pos{File: "f", Line: 1, Col: 2}, Phase: diagnostic.PhaseParse, Level: diagnostic.LevelCheck,
		Code: "C", Message: "m", Advice: "a", Basis: []string{"b"}, OperationID: "op",
	}
	if !diagnostic.Equal(base, base) {
		t.Fatal("a diagnostic must equal itself")
	}
	edits := map[string]func(*diagnostic.Diagnostic){
		"pos":         func(d *diagnostic.Diagnostic) { d.Col = 3 },
		"phase":       func(d *diagnostic.Diagnostic) { d.Phase = diagnostic.PhaseValidate },
		"level":       func(d *diagnostic.Diagnostic) { d.Level = diagnostic.LevelLint },
		"code":        func(d *diagnostic.Diagnostic) { d.Code = "D" },
		"message":     func(d *diagnostic.Diagnostic) { d.Message = "n" },
		"advice":      func(d *diagnostic.Diagnostic) { d.Advice = "" },
		"operationID": func(d *diagnostic.Diagnostic) { d.OperationID = "" },
		"basis":       func(d *diagnostic.Diagnostic) { d.Basis = []string{"c"} },
	}
	for name, edit := range edits {
		d := base
		edit(&d)
		if diagnostic.Equal(base, d) {
			t.Errorf("%s differs but Equal is true", name)
		}
	}
}
