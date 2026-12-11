//ff:func feature=file type=util control=sequence
//ff:what TestLocalFileRoot — 없는 루트: 내려받기는 없음 오류, 지우기는 성공, 올리기는 루트를 만들고, 루트를 만들 수 없으면 오류
package file

import (
	"context"
	"errors"
	"io/fs"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func TestLocalFileRoot(t *testing.T) {
	ctx := context.Background()
	base := t.TempDir()
	f := NewLocalFile(filepath.Join(base, "missing"))
	if _, err := f.Download(ctx, "a.txt"); !errors.Is(err, fs.ErrNotExist) {
		t.Fatalf("download under a missing root: %v", err)
	}
	if err := f.Delete(ctx, "a.txt"); err != nil {
		t.Fatalf("delete under a missing root: %v", err)
	}
	if err := f.Upload(ctx, "a.txt", strings.NewReader("x")); err != nil {
		t.Fatalf("upload creates the root: %v", err)
	}
	file := filepath.Join(base, "file")
	if err := os.WriteFile(file, nil, 0o644); err != nil {
		t.Fatal(err)
	}
	if err := NewLocalFile(filepath.Join(file, "root")).Upload(ctx, "a.txt", strings.NewReader("x")); err == nil {
		t.Fatal("root under a file: want error")
	}
	if err := NewLocalFile(file).Upload(ctx, "a.txt", strings.NewReader("x")); err == nil {
		t.Fatal("root is a file: want error")
	}
}
