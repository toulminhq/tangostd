//ff:func feature=expression type=util control=sequence
//ff:what TestFuncs — Funcs is valid and lists exactly the package's exported rule funcs (R2)
package expression

import "testing"

func TestFuncs(t *testing.T) {
	if err := Funcs.Check("."); err != nil {
		t.Fatal(err)
	}
}
