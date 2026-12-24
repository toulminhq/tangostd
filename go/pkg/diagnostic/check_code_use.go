//ff:func feature=diagnostic type=rule control=iteration dimension=1
//ff:what CheckCodeUse — 손으로 쓴 Go 파일이 codes.yaml의 살아 있는 상수를 모두 쓰고 코드 꼴 문자열 리터럴을 쓰지 않는지 검사한다
package diagnostic

import (
	"fmt"
	"go/token"
	"strings"
)

// CheckCodeUse checks that the codes a package can report are exactly the
// live codes of its codes.yaml. It reads the hand-written Go files of dirs
// (not _test.go, not _gen.go): every live constant must be referenced in
// at least one of them, and no string literal may have the shape of a
// diagnostic code (code it through the generated constant instead). Pass
// more than one directory when the codes are reported by another package
// (schema codes, reported by postgres).
func CheckCodeUse(infos []CodeInfo, dirs ...string) []error {
	used := map[string]bool{}
	var errs []error
	fset := token.NewFileSet()
	for _, path := range goFiles(dirs, &errs) {
		errs = append(errs, scanCodeUse(fset, path, used)...)
	}
	for _, c := range infos {
		if !c.Retired && !used[c.Name] {
			errs = append(errs, fmt.Errorf("%s (%s) is live in codes.yaml but never used in %s", c.Name, c.Code, strings.Join(dirs, ", ")))
		}
	}
	return errs
}
