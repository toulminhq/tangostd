//ff:func feature=diagnostic type=test control=sequence
//ff:what scanCodeUse — 식별자 쓰임을 기록하고 코드 리터럴을 오류로, 파싱 안 되는 파일은 오류 하나
package diagnostic

import (
	"go/token"
	"os"
	"path/filepath"
	"testing"
)

func TestScanCodeUse(t *testing.T) {
	dir := t.TempDir()
	good, bad := filepath.Join(dir, "good.go"), filepath.Join(dir, "bad.go")
	os.WriteFile(good, []byte("package p\n\nvar x = CodeA + \"MFL-001\" + \"plain\"\n"), 0o644)
	os.WriteFile(bad, []byte("package\n"), 0o644)
	used := map[string]bool{}
	fset := token.NewFileSet()
	if errs := scanCodeUse(fset, good, used); len(errs) != 1 || !used["CodeA"] || !used["x"] {
		t.Errorf("good: %v, used %v", errs, used)
	}
	if errs := scanCodeUse(fset, bad, used); len(errs) != 1 {
		t.Errorf("bad: %v", errs)
	}
}
