//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFormatIntervalTime — H/M/S·소수부·음수·0초를 직렬화한다
package pgtypex

import "testing"

func TestFormatIntervalTime(t *testing.T) {
	if got := formatIntervalTime(int64(3661)*1_000_000 + 500_000); got != "1H1M1.5S" {
		t.Errorf("1h1m1.5s=%q", got)
	}
	if got := formatIntervalTime(-3600 * 1_000_000); got != "-1H" {
		t.Errorf("-1h=%q", got)
	}
	if got := formatIntervalTime(-60 * 1_000_000); got != "-1M" {
		t.Errorf("-1m=%q", got)
	}
	if got := formatIntervalTime(-500_000); got != "-0.5S" {
		t.Errorf("-0.5s=%q", got)
	}
	if got := formatIntervalTime(0); got != "0S" {
		t.Errorf("0=%q", got)
	}
}
