//ff:func feature=file type=util control=sequence
//ff:what TestLocalFileDownload — opens an existing file; a missing file or a key out of the root is an error
package file

import (
	"context"
	"io"
	"os"
	"path/filepath"
	"testing"
)

func TestLocalFileDownload(t *testing.T) {
	ctx := context.Background()
	root := t.TempDir()
	if err := os.WriteFile(filepath.Join(root, "a.txt"), []byte("hello"), 0o644); err != nil {
		t.Fatal(err)
	}
	f := NewLocalFile(root)
	rc, err := f.Download(ctx, "a.txt")
	if err != nil {
		t.Fatal(err)
	}
	got, _ := io.ReadAll(rc)
	rc.Close()
	if string(got) != "hello" {
		t.Fatalf("got %q", got)
	}
	if _, err := f.Download(ctx, "missing.txt"); err == nil {
		t.Fatal("missing file: want error")
	}
	if rc, err := f.Download(ctx, "../a.txt"); err == nil || rc != nil {
		t.Fatalf("key out of the root: got (%v, %v), want an error", rc, err)
	}
}
