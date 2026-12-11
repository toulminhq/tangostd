//ff:func feature=pgtypex type=util control=iteration dimension=1
//ff:what TestIntervalOverflow — 넘치는 ISO 8601 기간(년·월·일·시·분·초)은 음수로 감기지 않고 오류이며, 범위 안 기간은 그대로다
package pgtypex

import (
	"math"
	"testing"
)

func TestIntervalOverflow(t *testing.T) {
	for _, s := range []string{
		"P178956971Y",              // 178956971*12 > MaxInt32
		"P2147483647M1M",           // MaxInt32 + 1 months
		"P-2147483648D-1D",         // MinInt32 - 1 days
		"PT2562047789H",            // hours past MaxInt64 µs
		"PT-153722867281M",         // minutes past MinInt64 µs
		"PT9223372036855S",         // seconds past MaxInt64 µs
		"PT9223372036854.999999S",  // fraction pushes past MaxInt64 µs
		"PT2562047788H2562047788H", // sum past MaxInt64 µs
		"PT-2562047788H-2562047788H",
	} {
		if v, err := parseIntervalISO(s); err == nil {
			t.Errorf("%s: want error, got %+v", s, v)
		}
	}
	v, err := parseIntervalISO("P1Y2M3DT4H5M6.5S")
	if err != nil || v.Months != 14 || v.Days != 3 || v.Microseconds != (4*3600+5*60+6)*1_000_000+500_000 {
		t.Fatalf("normal: %+v, %v", v, err)
	}
	var d int32 = math.MaxInt32
	if err := addScaled32(&d, 1, 1); err == nil || d != math.MaxInt32 {
		t.Fatalf("addScaled32 overflow: %d, %v", d, err)
	}
	var u int64 = math.MinInt64
	if err := addScaled64(&u, -1, 1); err == nil || u != math.MinInt64 {
		t.Fatalf("addScaled64 underflow: %d, %v", u, err)
	}
}
