//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what visitCodeUse — 식별자는 기록, 코드 꼴 문자열만 오류(교차 코드 꼴 포함, 다른 문자열·숫자·따옴표 아닌 리터럴·다른 노드는 통과)
package diagnostic

import (
	"go/ast"
	"go/token"
	"testing"
)

func TestVisitCodeUse(t *testing.T) {
	fset := token.NewFileSet()
	used := map[string]bool{}
	if errs := visitCodeUse(fset, &ast.Ident{Name: "CodeA"}, used); errs != nil || !used["CodeA"] {
		t.Errorf("ident: %v %v", errs, used)
	}
	for _, c := range []struct {
		lit  *ast.BasicLit
		errs int
	}{
		{&ast.BasicLit{Kind: token.STRING, Value: `"TGV-030"`}, 1},
		{&ast.BasicLit{Kind: token.STRING, Value: `"TGV"`}, 0},
		{&ast.BasicLit{Kind: token.STRING, Value: `"FTOAV-001"`}, 1},
		{&ast.BasicLit{Kind: token.STRING, Value: `"FTOA"`}, 0},
		{&ast.BasicLit{Kind: token.STRING, Value: "`STP-010`"}, 1},
		{&ast.BasicLit{Kind: token.STRING, Value: `"plain"`}, 0},
		{&ast.BasicLit{Kind: token.STRING, Value: `"bad`}, 0},
		{&ast.BasicLit{Kind: token.INT, Value: `1`}, 0},
	} {
		if errs := visitCodeUse(fset, c.lit, used); len(errs) != c.errs {
			t.Errorf("%s: %v", c.lit.Value, errs)
		}
	}
	if errs := visitCodeUse(fset, &ast.File{}, used); errs != nil {
		t.Errorf("other node: %v", errs)
	}
}
