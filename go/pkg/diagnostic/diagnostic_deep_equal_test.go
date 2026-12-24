//ff:func feature=diagnostic type=test control=sequence
//ff:what Diagnostic DeepEqual — 동일 값의 Diagnostic 이 reflect.DeepEqual 로 일치
package diagnostic_test

import (
	"reflect"
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

// TestDiagnostic_DeepEqual verifies that two Diagnostics with the same values compare equal via reflect.DeepEqual.
func TestDiagnostic_DeepEqual(t *testing.T) {
	mk := func() diagnostic.Diagnostic {
		return diagnostic.Diagnostic{
			Pos:     diagnostic.Pos{File: "a.yaml", Line: 1, Col: 1},
			Phase:   diagnostic.PhaseParse,
			Level:   diagnostic.LevelLint,
			Code:    "X-1",
			Message: "m",
			Advice:  "adv",
			Basis:   []string{"b"},
		}
	}
	a, b := mk(), mk()

	if !reflect.DeepEqual(a, b) {
		t.Errorf("DeepEqual: want equal, got diff\n  a=%+v\n  b=%+v", a, b)
	}

	b.Line = 2
	if reflect.DeepEqual(a, b) {
		t.Errorf("DeepEqual: want diff after Line change, still equal")
	}
}
