//ff:func feature=rules type=util control=sequence
//ff:what repoImports — 저장소 안 모든 패키지(시험 파일 제외)의 import 경로를 패키지 import 경로별로 모은다
package tangostd

import (
	"go/parser"
	"go/token"
	"io/fs"
	"path"
	"path/filepath"
	"strconv"
	"strings"
	"testing"
)

// repoImports walks the repository root and returns, per in-repo package
// import path, the imports of its non-test .go files. Every file is parsed
// regardless of build tags, so a tag cannot hide an import. Directories
// starting with "." or "_", testdata and vendor are skipped, as the go tool
// does.
func repoImports(t *testing.T, module string) map[string][]string {
	t.Helper()
	fset := token.NewFileSet()
	out := map[string][]string{}
	err := filepath.WalkDir(".", func(p string, d fs.DirEntry, err error) error {
		if err != nil {
			return err
		}
		name := d.Name()
		if d.IsDir() && p != "." && (strings.HasPrefix(name, ".") || strings.HasPrefix(name, "_") || name == "testdata" || name == "vendor") {
			return filepath.SkipDir
		}
		if d.IsDir() || !strings.HasSuffix(name, ".go") || strings.HasSuffix(name, "_test.go") {
			return nil
		}
		f, err := parser.ParseFile(fset, p, nil, parser.ImportsOnly)
		if err != nil {
			return err
		}
		pkg := path.Join(module, filepath.ToSlash(filepath.Dir(p)))
		for _, imp := range f.Imports {
			ip, _ := strconv.Unquote(imp.Path.Value)
			out[pkg] = append(out[pkg], ip)
		}
		if _, ok := out[pkg]; !ok {
			out[pkg] = nil
		}
		return nil
	})
	if err != nil {
		t.Fatal(err)
	}
	return out
}
