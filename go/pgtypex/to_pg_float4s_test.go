//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgFloat4s — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgFloat4s(t *testing.T) {
	src := []float32{float32(1.5), float32(-2.25)}
	out := ToPgFloat4s(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Float32 != src[0] || out[1].Float32 != src[1] {
		t.Fatalf("ToPgFloat4s: %+v", out)
	}
	if ToPgFloat4s(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
