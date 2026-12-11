//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgIntervals — 원소별로 감싸고 실패 원소만 Valid:false, nil 은 nil
package pgtypex

import "testing"

func TestToPgIntervals(t *testing.T) {
	out := ToPgIntervals([]string{"PT1H", "bad"})
	if len(out) != 2 || !out[0].Valid || out[1].Valid {
		t.Fatalf("ToPgIntervals: %+v", out)
	}
	if ToPgIntervals(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
