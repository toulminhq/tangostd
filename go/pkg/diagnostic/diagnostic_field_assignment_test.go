//ff:func feature=diagnostic type=test control=sequence
//ff:what Diagnostic field assignment — 각 필드가 할당·비교 가능한지 검증
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

// TestDiagnostic_FieldAssignment verifies that each field can be assigned and compared.
func TestDiagnostic_FieldAssignment(t *testing.T) {
	d := diagnostic.Diagnostic{
		Pos:         diagnostic.Pos{File: "spec.yaml", Line: 42, Col: 7},
		Phase:       diagnostic.PhaseValidate,
		Level:       diagnostic.LevelCheck,
		Code:        "X-1",
		Message:     "bad thing",
		Advice:      "fix it",
		Basis:       []string{"no exception held"},
		OperationID: "GetUser",
	}

	if d.File != "spec.yaml" || d.Line != 42 || d.Col != 7 {
		t.Errorf("Pos: want spec.yaml:42:7, got %s:%d:%d", d.File, d.Line, d.Col)
	}
	if d.Phase != diagnostic.PhaseValidate {
		t.Errorf("Phase: want %q, got %q", diagnostic.PhaseValidate, d.Phase)
	}
	if d.Level != diagnostic.LevelCheck {
		t.Errorf("Level: want %q, got %q", diagnostic.LevelCheck, d.Level)
	}
	if d.Code != "X-1" {
		t.Errorf("Code: want %q, got %q", "X-1", d.Code)
	}
	if d.Message != "bad thing" {
		t.Errorf("Message: want %q, got %q", "bad thing", d.Message)
	}
	if d.Advice != "fix it" {
		t.Errorf("Advice: want %q, got %q", "fix it", d.Advice)
	}
	if len(d.Basis) != 1 || d.Basis[0] != "no exception held" {
		t.Errorf("Basis: want [no exception held], got %v", d.Basis)
	}
	if d.OperationID != "GetUser" {
		t.Errorf("OperationID: want %q, got %q", "GetUser", d.OperationID)
	}
}
