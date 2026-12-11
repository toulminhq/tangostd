//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgNumerics — 원소별로 감싸고 실패 원소만 Valid:false, nil 은 nil
package pgtypex

import "testing"

func TestToPgNumerics(t *testing.T) {
	out := ToPgNumerics([]string{"2.5", "bad"})
	if len(out) != 2 || !out[0].Valid || out[1].Valid || FromPgNumeric(out[0]) != "2.5" {
		t.Fatalf("ToPgNumerics: %+v", out)
	}
	if ToPgNumerics(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
