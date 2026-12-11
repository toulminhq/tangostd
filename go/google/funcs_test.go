//ff:func feature=google type=util control=sequence
//ff:what TestFuncs — Funcs is valid and lists exactly the package's exported rule/do funcs (R2)
package google

import "testing"

func TestFuncs(t *testing.T) {
	if err := Funcs.Check("."); err != nil {
		t.Fatal(err)
	}
}
