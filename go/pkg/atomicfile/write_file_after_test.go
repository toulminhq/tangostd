//ff:func feature=atomicfile type=util control=sequence
//ff:what TestWriteFileAfter — before 때는 같은 폴더의 숨김 임시 파일에 새 내용이 다 있고 대상은 그대로, 끝나면 대상만 새 내용으로 남는다
package atomicfile

import (
	"path/filepath"
	"strings"
	"testing"
)

func TestWriteFileAfter(t *testing.T) {
	dir := t.TempDir()
	p := filepath.Join(dir, "a.md")
	if err := WriteFile(p, []byte("old"), 0o640); err != nil {
		t.Fatal(err)
	}
	calls := 0
	err := WriteFileAfter(p, []byte("new"), 0o644, func() error {
		calls++
		wantFile(t, p, "old", 0o640)
		temps, err := filepath.Glob(filepath.Join(dir, ".tmp-*"))
		if err != nil || len(temps) != 1 {
			t.Fatalf("temporary files = %q, %v; want one", temps, err)
		}
		if strings.HasSuffix(temps[0], ".md") {
			t.Fatalf("%s looks like a document", temps[0])
		}
		wantFile(t, temps[0], "new", 0o640)
		return nil
	})
	if err != nil || calls != 1 {
		t.Fatalf("err = %v, before called %d times; want nil, once", err, calls)
	}
	wantFile(t, p, "new", 0o640)
	wantNames(t, dir, "a.md")
}
