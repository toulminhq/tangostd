//ff:func feature=file type=util control=sequence
//ff:what TestOpenLocalRoot — 루트 밖 키는 bad_request, create면 루트를 만들고(실패는 그대로), 없는 루트는 OpenRoot 오류, 정상이면 루트와 OS 꼴 키
package file

import (
	stderrors "errors"
	"io/fs"
	"os"
	"path/filepath"
	"testing"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
)

// TestOpenLocalRoot covers every branch of openLocalRoot.
func TestOpenLocalRoot(t *testing.T) {
	dir := t.TempDir()

	_, _, err := openLocalRoot(dir, "../x", false)
	var se *toulminerrors.ServiceError
	if !stderrors.As(err, &se) || se.Status != 0 || se.Code != "bad_request" {
		t.Fatalf("key out of the root: got %v, want a bad_request ServiceError", err)
	}

	blocker := filepath.Join(dir, "file")
	if err := os.WriteFile(blocker, []byte("x"), 0o644); err != nil {
		t.Fatal(err)
	}
	if r, _, err := openLocalRoot(filepath.Join(blocker, "root"), "a.txt", true); err == nil || r != nil {
		t.Fatalf("MkdirAll under a file: got (%v, %v), want an error", r, err)
	}

	if _, _, err := openLocalRoot(filepath.Join(dir, "missing"), "a.txt", false); !stderrors.Is(err, fs.ErrNotExist) {
		t.Fatalf("missing root: got %v, want fs.ErrNotExist", err)
	}

	created := filepath.Join(dir, "new")
	r, name, err := openLocalRoot(created, "a/b.txt", true)
	if err != nil {
		t.Fatal(err)
	}
	defer r.Close()
	if name != filepath.FromSlash("a/b.txt") {
		t.Errorf("name = %q", name)
	}
	if st, err := os.Stat(created); err != nil || !st.IsDir() {
		t.Errorf("root not created: %v", err)
	}
}
