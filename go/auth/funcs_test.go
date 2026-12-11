//ff:func feature=auth type=util control=sequence
//ff:what TestFuncs — Funcs 가 유효하고 패키지의 공개 rule/do 함수와 정확히 일치한다 (R2)
package auth

import "testing"

func TestFuncs(t *testing.T) {
	if err := Funcs.Check("."); err != nil {
		t.Fatal(err)
	}
}
