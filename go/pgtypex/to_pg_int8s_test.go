//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt8s — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgInt8s(t *testing.T) {
	src := []int64{int64(42), int64(-7)}
	out := ToPgInt8s(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Int64 != src[0] || out[1].Int64 != src[1] {
		t.Fatalf("ToPgInt8s: %+v", out)
	}
	if ToPgInt8s(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
