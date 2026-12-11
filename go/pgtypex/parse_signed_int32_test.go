//ff:func feature=pgtypex type=util control=sequence
//ff:what TestParseSignedInt32 — 부호 있는 십진수와 오류·범위 초과
package pgtypex

import "testing"

func TestParseSignedInt32(t *testing.T) {
	if got, err := parseSignedInt32("-12"); err != nil || got != -12 {
		t.Errorf("-12=%d %v", got, err)
	}
	if _, err := parseSignedInt32("3000000000"); err == nil {
		t.Error("out of int32 range must fail")
	}
}
