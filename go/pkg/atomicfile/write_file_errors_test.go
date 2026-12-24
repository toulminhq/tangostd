//ff:func feature=atomicfile type=util control=sequence
//ff:what TestWriteFileErrors — 없는 폴더, 부모가 파일, 대상이 폴더면 오류이고 폴더를 만들거나 임시 파일을 남기지 않는다
package atomicfile

import (
	"errors"
	"io/fs"
	"os"
	"path/filepath"
	"testing"
)

func TestWriteFileErrors(t *testing.T) {
	dir := t.TempDir()
	if err := WriteFile(filepath.Join(dir, "none", "a"), nil, 0o644); !errors.Is(err, fs.ErrNotExist) {
		t.Fatalf("missing folder: %v", err)
	}
	file := filepath.Join(dir, "file")
	if err := os.WriteFile(file, []byte("old"), 0o644); err != nil {
		t.Fatal(err)
	}
	if err := WriteFile(filepath.Join(file, "a"), nil, 0o644); err == nil {
		t.Fatal("parent is a file: want an error")
	}
	if err := os.Mkdir(filepath.Join(dir, "sub"), 0o755); err != nil {
		t.Fatal(err)
	}
	if err := WriteFile(filepath.Join(dir, "sub"), []byte("x"), 0o644); err == nil {
		t.Fatal("target is a folder: want an error")
	}
	wantFile(t, file, "old", 0o644)
	wantNames(t, dir, "file", "sub")
}
