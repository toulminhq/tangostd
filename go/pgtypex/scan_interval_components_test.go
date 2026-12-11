//ff:func feature=pgtypex type=util control=sequence
//ff:what TestScanIntervalComponents — 빈 본문·누적·숫자 없음·단위 없음·단위 오류
package pgtypex

import "testing"

func TestScanIntervalComponents(t *testing.T) {
	var months, days int32
	if err := scanIntervalComponents("", false, &months, &days, nil); err != nil || months != 0 {
		t.Errorf("empty: %v", err)
	}
	if err := scanIntervalComponents("1Y-2M+3D", false, &months, &days, nil); err != nil || months != 10 || days != 3 {
		t.Errorf("date: months=%d days=%d %v", months, days, err)
	}
	var us int64
	if err := scanIntervalComponents("1H0.5S", true, nil, nil, &us); err != nil || us != 3_600_500_000 {
		t.Errorf("time: us=%d %v", us, err)
	}
	if err := scanIntervalComponents("Y", false, &months, &days, nil); err == nil {
		t.Error("missing number must fail")
	}
	if err := scanIntervalComponents("12", false, &months, &days, nil); err == nil {
		t.Error("missing unit must fail")
	}
	if err := scanIntervalComponents("1Q", false, &months, &days, nil); err == nil {
		t.Error("unknown unit must fail")
	}
}
