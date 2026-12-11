//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFormatIntervalDate — Y/M/D 컴포넌트를 직렬화하고 0 은 생략한다
package pgtypex

import "testing"

func TestFormatIntervalDate(t *testing.T) {
	if got := formatIntervalDate(14, 5); got != "1Y2M5D" {
		t.Errorf("14,5=%q", got)
	}
	if got := formatIntervalDate(0, 0); got != "" {
		t.Errorf("0,0=%q", got)
	}
}
