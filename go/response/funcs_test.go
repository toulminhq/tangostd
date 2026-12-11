//ff:func feature=response type=util control=sequence
//ff:what TestFuncs — Funcs is valid and lists exactly the package's exported rule/do funcs (R2)
package response

import "testing"

func TestFuncs(t *testing.T) {
	if err := Funcs.Check("."); err != nil {
		t.Fatal(err)
	}
}
