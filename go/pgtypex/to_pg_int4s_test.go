//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt4s — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgInt4s(t *testing.T) {
	src := []int32{int32(42), int32(-7)}
	out := ToPgInt4s(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Int32 != src[0] || out[1].Int32 != src[1] {
		t.Fatalf("ToPgInt4s: %+v", out)
	}
	if ToPgInt4s(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
