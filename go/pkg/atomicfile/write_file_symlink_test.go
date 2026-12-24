//ff:func feature=atomicfile type=util control=sequence
//ff:what TestWriteFileSymlink — 심볼릭 링크 자리는 링크가 일반 파일로 바뀌고 가리키던 파일은 그대로, 권한은 가리키던 파일의 것
package atomicfile

import (
	"os"
	"path/filepath"
	"testing"
)

func TestWriteFileSymlink(t *testing.T) {
	dir := t.TempDir()
	real, link := filepath.Join(dir, "real"), filepath.Join(dir, "link")
	if err := os.WriteFile(real, []byte("old"), 0o600); err != nil {
		t.Fatal(err)
	}
	if err := os.Symlink(real, link); err != nil {
		t.Skip(err)
	}
	if err := WriteFile(link, []byte("new"), 0o644); err != nil {
		t.Fatal(err)
	}
	wantFile(t, link, "new", 0o600)
	wantFile(t, real, "old", 0o600)
}
