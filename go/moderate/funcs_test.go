//ff:func feature=moderate type=util control=sequence
//ff:what TestFuncs — Funcs is valid and lists exactly the package's exported rule/do funcs (R2)
package moderate

import "testing"

func TestFuncs(t *testing.T) {
	if err := Funcs.Check("."); err != nil {
		t.Fatal(err)
	}
}
