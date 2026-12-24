//ff:func feature=diagnostic type=rule control=sequence
//ff:what scanCodeUse — Go 파일 하나에서 쓰인 식별자를 모으고 코드 꼴 문자열 리터럴을 오류로 낸다
package diagnostic

import (
	"go/ast"
	"go/parser"
	"go/token"
)

// scanCodeUse parses the Go file at path, marks every identifier it uses
// in used and returns an error for each string literal shaped like a
// diagnostic code. A file that does not parse is one error.
func scanCodeUse(fset *token.FileSet, path string, used map[string]bool) []error {
	f, err := parser.ParseFile(fset, path, nil, parser.SkipObjectResolution)
	if err != nil {
		return []error{err}
	}
	var errs []error
	ast.Inspect(f, func(n ast.Node) bool {
		errs = append(errs, visitCodeUse(fset, n, used)...)
		return true
	})
	return errs
}
