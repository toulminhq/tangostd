//ff:func feature=diagnostic type=rule control=selection
//ff:what visitCodeUse — AST 노드 하나: 식별자는 쓰임으로 기록하고, 코드 꼴 문자열 리터럴은 오류로 낸다
package diagnostic

import (
	"fmt"
	"go/ast"
	"go/token"
	"strconv"
)

// visitCodeUse records an identifier in used, and reports a string
// literal whose value has the shape of a diagnostic code: the code must
// come from the generated constant.
func visitCodeUse(fset *token.FileSet, n ast.Node, used map[string]bool) []error {
	switch x := n.(type) {
	case *ast.Ident:
		used[x.Name] = true
	case *ast.BasicLit:
		s, err := strconv.Unquote(x.Value)
		if x.Kind == token.STRING && err == nil && codePattern.MatchString(s) {
			return []error{fmt.Errorf("%s: code literal %q: use the constant generated from codes.yaml", fset.Position(x.Pos()), s)}
		}
	}
	return nil
}
