//ff:func feature=file type=util control=sequence
//ff:what TestDelete — removes the stored file; an already missing file is success; input errors pass through; before Init it is an error
package file

import (
	"os"
	"path/filepath"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDelete(t *testing.T) {
	root := t.TempDir()
	path := filepath.Join(root, "a.txt")
	if err := os.WriteFile(path, []byte("x"), 0o644); err != nil {
		t.Fatal(err)
	}
	Init(NewLocalFile(root))
	ctx := toulmin.NewContext()
	key := toulmin.Backing{toulmin.InSpec{Name: "key", Value: "a.txt"}}
	if err := Delete(ctx, key); err != nil {
		t.Fatal(err)
	}
	if _, err := os.Stat(path); !os.IsNotExist(err) {
		t.Fatalf("file still there: %v", err)
	}
	if err := Delete(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("missing key: want error")
	}
	if err := Delete(ctx, key); err != nil {
		t.Fatalf("already missing file must be success: %v", err)
	}
	Init(nil)
	if err := Delete(ctx, key); err == nil {
		t.Fatal("before Init: want error")
	}
}
