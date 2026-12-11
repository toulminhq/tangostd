//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgTexts — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgTexts(t *testing.T) {
	src := []string{"hello", "world"}
	out := ToPgTexts(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].String != src[0] || out[1].String != src[1] {
		t.Fatalf("ToPgTexts: %+v", out)
	}
	if ToPgTexts(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
