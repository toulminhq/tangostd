//ff:func feature=file type=util control=sequence
//ff:what TestUpload — stores body and outputs key; input, storage and output errors pass through; before Init it is an error
package file

import (
	"os"
	"path/filepath"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestUpload(t *testing.T) {
	root := t.TempDir()
	Init(NewLocalFile(root))
	ctx := toulmin.NewContext()
	key := toulmin.InSpec{Name: "key", Value: "a/b.txt"}
	body := toulmin.InSpec{Name: "body", Value: "hello"}
	if err := Upload(ctx, toulmin.Backing{key, body, toulmin.OutSpec{Name: "key", Path: []string{"stored"}}}); err != nil {
		t.Fatal(err)
	}
	if got, err := os.ReadFile(filepath.Join(root, "a/b.txt")); err != nil || string(got) != "hello" {
		t.Fatalf("file %q, %v", got, err)
	}
	if v, _ := ctx.Get("stored"); v != "a/b.txt" {
		t.Fatalf("stored = %v", v)
	}
	if err := Upload(ctx, toulmin.Backing{body}); err == nil {
		t.Fatal("missing key: want error")
	}
	if err := Upload(ctx, toulmin.Backing{key}); err == nil {
		t.Fatal("missing body: want error")
	}
	if err := Upload(ctx, toulmin.Backing{key, body, toulmin.OutSpec{Name: "key"}}); err == nil {
		t.Fatal("bad out path: want error")
	}
	if err := Upload(ctx, toulmin.Backing{toulmin.InSpec{Name: "key", Value: "a/b.txt/c"}, body}); err == nil {
		t.Fatal("storage failure: want error")
	}
	Init(nil)
	if err := Upload(ctx, toulmin.Backing{key, body}); err == nil {
		t.Fatal("before Init: want error")
	}
}
