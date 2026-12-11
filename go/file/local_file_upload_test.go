//ff:func feature=file type=util control=sequence
//ff:what TestLocalFileUpload — writes nested paths; a key out of the root, MkdirAll, Create and Copy failures pass through
package file

import (
	"context"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"testing/iotest"
)

func TestLocalFileUpload(t *testing.T) {
	ctx := context.Background()
	root := t.TempDir()
	f := NewLocalFile(root)
	if err := f.Upload(ctx, "a/b/c.txt", strings.NewReader("nested")); err != nil {
		t.Fatal(err)
	}
	if got, err := os.ReadFile(filepath.Join(root, "a/b/c.txt")); err != nil || string(got) != "nested" {
		t.Fatalf("got %q, %v", got, err)
	}
	if err := f.Upload(ctx, "a/b/c.txt/d.txt", strings.NewReader("x")); err == nil {
		t.Fatal("MkdirAll under a file: want error")
	}
	if err := f.Upload(ctx, "a/b", strings.NewReader("x")); err == nil {
		t.Fatal("Create over a directory: want error")
	}
	if err := f.Upload(ctx, "../e.txt", strings.NewReader("x")); err == nil {
		t.Fatal("key out of the root: want error")
	}
	if err := f.Upload(ctx, "e.txt", iotest.ErrReader(os.ErrClosed)); err == nil {
		t.Fatal("Copy from failing reader: want error")
	}
}
