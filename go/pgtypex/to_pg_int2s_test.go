//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt2s — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgInt2s(t *testing.T) {
	src := []int16{int16(42), int16(-7)}
	out := ToPgInt2s(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Int16 != src[0] || out[1].Int16 != src[1] {
		t.Fatalf("ToPgInt2s: %+v", out)
	}
	if ToPgInt2s(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
