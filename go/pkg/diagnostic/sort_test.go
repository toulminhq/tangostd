//ff:func feature=diagnostic type=test control=sequence
//ff:what Sort — 위치·코드 순 안정 정렬, 같은 키는 원래 순서
package diagnostic_test

import (
	"slices"
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestSort(t *testing.T) {
	d := func(line int, code, msg string) diagnostic.Diagnostic {
		return diagnostic.Diagnostic{Pos: diagnostic.Pos{File: "a.hurl", Line: line, Col: 1}, Code: code, Message: msg}
	}
	in := []diagnostic.Diagnostic{d(3, "A", "x"), d(1, "B", "y"), d(1, "B", "x"), d(1, "A", "z")}
	want := []diagnostic.Diagnostic{d(1, "A", "z"), d(1, "B", "y"), d(1, "B", "x"), d(3, "A", "x")}
	diagnostic.Sort(in)
	if !slices.EqualFunc(in, want, diagnostic.Equal) {
		t.Errorf("Sort = %v, want %v", in, want)
	}
	diagnostic.Sort(nil)
}
