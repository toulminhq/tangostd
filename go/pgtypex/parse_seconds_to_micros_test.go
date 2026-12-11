//ff:func feature=pgtypex type=util control=sequence
//ff:what TestParseSecondsToMicros — 부호·소수부 채움/자름·정수부/소수부 오류·int64 넘침
package pgtypex

import "testing"

func TestParseSecondsToMicros(t *testing.T) {
	if got, err := parseSecondsToMicros("-1.5"); err != nil || got != -1_500_000 {
		t.Errorf("-1.5=%d %v", got, err)
	}
	if got, err := parseSecondsToMicros("+2"); err != nil || got != 2_000_000 {
		t.Errorf("+2=%d %v", got, err)
	}
	if got, err := parseSecondsToMicros("1.1234567"); err != nil || got != 1_123_456 {
		t.Errorf("1.1234567=%d %v", got, err)
	}
	if _, err := parseSecondsToMicros("x"); err == nil {
		t.Error("bad int part must fail")
	}
	if _, err := parseSecondsToMicros("1.ab"); err == nil {
		t.Error("bad frac part must fail")
	}
	if _, err := parseSecondsToMicros("10000000000000"); err == nil {
		t.Error("int part out of range must fail")
	}
	if _, err := parseSecondsToMicros("9223372036854.999999"); err == nil {
		t.Error("frac part past int64 must fail")
	}
}
