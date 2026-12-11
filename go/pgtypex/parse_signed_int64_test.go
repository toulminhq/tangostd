//ff:func feature=pgtypex type=util control=sequence
//ff:what TestParseSignedInt64 — 부호 있는 십진수와 오류
package pgtypex

import "testing"

func TestParseSignedInt64(t *testing.T) {
	if got, err := parseSignedInt64("+3000000000"); err != nil || got != 3_000_000_000 {
		t.Errorf("+3000000000=%d %v", got, err)
	}
	if _, err := parseSignedInt64("x"); err == nil {
		t.Error("bad number must fail")
	}
}
