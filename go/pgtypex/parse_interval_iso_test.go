//ff:func feature=pgtypex type=util control=sequence
//ff:what TestParseIntervalISO — P 접두·빈 본문·날짜부/시간부 오류와 정상 파싱
package pgtypex

import "testing"

func TestParseIntervalISO(t *testing.T) {
	if _, err := parseIntervalISO("1D"); err == nil {
		t.Error("missing P must fail")
	}
	if _, err := parseIntervalISO("PT"); err == nil {
		t.Error("empty body must fail")
	}
	if _, err := parseIntervalISO("P1X"); err == nil {
		t.Error("bad date unit must fail")
	}
	if _, err := parseIntervalISO("PT1X"); err == nil {
		t.Error("bad time unit must fail")
	}
	v, err := parseIntervalISO("P1Y2M5DT1H1M1.5S")
	if err != nil || !v.Valid || v.Months != 14 || v.Days != 5 || v.Microseconds != int64(3661)*1_000_000+500_000 {
		t.Fatalf("complex: %+v %v", v, err)
	}
}
