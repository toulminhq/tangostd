//ff:func feature=diagnostic type=test control=sequence
//ff:what Regression test that locks in the zero value of the Diagnostic struct
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

// TestDiagnostic_ZeroValue locks in the expected zero value of Diagnostic.
func TestDiagnostic_ZeroValue(t *testing.T) {
	var d diagnostic.Diagnostic

	if d.Pos != (diagnostic.Pos{}) {
		t.Errorf("Pos zero: want empty, got %+v", d.Pos)
	}
	if d.Phase != diagnostic.Phase("") {
		t.Errorf("Phase zero: want empty, got %q", d.Phase)
	}
	if d.Level != diagnostic.Level("") {
		t.Errorf("Level zero: want empty, got %q", d.Level)
	}
	if d.Code != "" || d.Message != "" || d.Advice != "" || d.OperationID != "" {
		t.Errorf("text zero: want empty, got %+v", d)
	}
	if d.Basis != nil {
		t.Errorf("Basis zero: want nil, got %v", d.Basis)
	}
}
