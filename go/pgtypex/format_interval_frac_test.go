//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFormatIntervalFrac — 6자리 0 채움·trailing zero 제거, 6자리 초과는 채움 없이
package pgtypex

import "testing"

func TestFormatIntervalFrac(t *testing.T) {
	if got := formatIntervalFrac(500000); got != ".5" {
		t.Errorf("500000=%q", got)
	}
	if got := formatIntervalFrac(1); got != ".000001" {
		t.Errorf("1=%q", got)
	}
	if got := formatIntervalFrac(1234567); got != ".1234567" {
		t.Errorf("1234567=%q", got)
	}
}
