//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgFloat8s — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgFloat8s(t *testing.T) {
	src := []float64{float64(3.14159), float64(-0.5)}
	out := ToPgFloat8s(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Float64 != src[0] || out[1].Float64 != src[1] {
		t.Fatalf("ToPgFloat8s: %+v", out)
	}
	if ToPgFloat8s(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
