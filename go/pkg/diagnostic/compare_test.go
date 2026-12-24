//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what Compare — 파일, 줄, 열, 코드 순. 나머지 필드는 순서에 쓰지 않는다
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestCompare(t *testing.T) {
	at := func(file string, line, col int, code string) diagnostic.Diagnostic {
		return diagnostic.Diagnostic{Pos: diagnostic.Pos{File: file, Line: line, Col: col}, Code: code}
	}
	cases := []struct {
		name string
		a, b diagnostic.Diagnostic
		want int
	}{
		{"file first", at("a.yaml", 9, 9, "Z"), at("b.yaml", 1, 1, "A"), -1},
		{"line before column", at("a.yaml", 1, 9, "Z"), at("a.yaml", 2, 1, "A"), -1},
		{"column before code", at("a.yaml", 2, 1, "Z"), at("a.yaml", 2, 3, "A"), -1},
		{"code last", at("a.yaml", 2, 3, "B"), at("a.yaml", 2, 3, "A"), 1},
		{"message ignored", diagnostic.Diagnostic{Code: "A", Message: "x"}, diagnostic.Diagnostic{Code: "A", Message: "y"}, 0},
	}
	for _, c := range cases {
		if got := diagnostic.Compare(c.a, c.b); got != c.want {
			t.Errorf("%s: Compare = %d, want %d", c.name, got, c.want)
		}
	}
}
