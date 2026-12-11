//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgBools — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
)

func TestToPgBools(t *testing.T) {
	src := []bool{true, false}
	out := ToPgBools(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Bool != src[0] || out[1].Bool != src[1] {
		t.Fatalf("ToPgBools: %+v", out)
	}
	if ToPgBools(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
