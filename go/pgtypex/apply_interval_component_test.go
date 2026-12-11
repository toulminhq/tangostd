//ff:func feature=pgtypex type=util control=iteration dimension=1
//ff:what TestApplyIntervalComponent — 단위별 누적·nil 포인터 건너뜀·숫자 오류·모르는 단위
package pgtypex

import "testing"

func TestApplyIntervalComponent(t *testing.T) {
	cases := []struct {
		num    string
		unit   byte
		isTime bool
		months int32
		days   int32
		us     int64
	}{
		{"2", 'Y', false, 24, 0, 0},
		{"3", 'M', false, 3, 0, 0},
		{"4", 'D', false, 0, 4, 0},
		{"1", 'H', true, 0, 0, 3_600_000_000},
		{"1", 'M', true, 0, 0, 60_000_000},
		{"1.5", 'S', true, 0, 0, 1_500_000},
	}
	for _, tc := range cases {
		var months, days int32
		var us int64
		if err := applyIntervalComponent(tc.num, tc.unit, tc.isTime, &months, &days, &us); err != nil || months != tc.months || days != tc.days || us != tc.us {
			t.Errorf("%s%c: months=%d days=%d us=%d %v", tc.num, tc.unit, months, days, us, err)
		}
		if err := applyIntervalComponent(tc.num, tc.unit, tc.isTime, nil, nil, nil); err != nil {
			t.Errorf("%s%c nil pointers: %v", tc.num, tc.unit, err)
		}
		if err := applyIntervalComponent("x", tc.unit, tc.isTime, nil, nil, nil); err == nil {
			t.Errorf("%c: bad number must fail", tc.unit)
		}
	}
	if err := applyIntervalComponent("1", 'S', false, nil, nil, nil); err == nil {
		t.Error("S in date half must fail")
	}
}
