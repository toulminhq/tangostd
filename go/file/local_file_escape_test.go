//ff:func feature=file type=util control=iteration dimension=1
//ff:what TestLocalFileEscape — ../·절대 경로·루트 밖 심볼릭 링크 키는 올리기·내려받기·지우기 모두 막히고(bad_request), 루트 안 키는 그대로 된다
package file

import (
	"context"
	"errors"
	"os"
	"path/filepath"
	"strings"
	"testing"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
)

func TestLocalFileEscape(t *testing.T) {
	ctx := context.Background()
	base := t.TempDir()
	root := filepath.Join(base, "root")
	outside := filepath.Join(base, "secret.txt")
	if err := os.WriteFile(outside, []byte("secret"), 0o644); err != nil {
		t.Fatal(err)
	}
	f := NewLocalFile(root)
	invalidKey := func(err error) bool {
		var se *toulminerrors.ServiceError
		return errors.As(err, &se) && se.Status == 0 && se.Code == "bad_request"
	}
	for _, key := range []string{"../secret.txt", "a/../../secret.txt", outside, ""} {
		if err := f.Upload(ctx, key, strings.NewReader("pwned")); !invalidKey(err) {
			t.Errorf("Upload(%q): %v", key, err)
		}
		if _, err := f.Download(ctx, key); !invalidKey(err) {
			t.Errorf("Download(%q): %v", key, err)
		}
		if err := f.Delete(ctx, key); !invalidKey(err) {
			t.Errorf("Delete(%q): %v", key, err)
		}
	}
	if got, _ := os.ReadFile(outside); string(got) != "secret" {
		t.Fatalf("outside file changed: %q", got)
	}
	if err := f.Upload(ctx, "in/a.txt", strings.NewReader("ok")); err != nil {
		t.Fatal(err)
	}
	if err := os.Symlink(base, filepath.Join(root, "link")); err != nil {
		t.Fatal(err)
	}
	if _, err := f.Download(ctx, "link/secret.txt"); err == nil {
		t.Fatal("symlink out of the root: want error")
	}
	if err := f.Delete(ctx, "link/secret.txt"); err == nil {
		t.Fatal("delete through symlink out of the root: want error")
	}
	if err := f.Upload(ctx, "link/secret.txt", strings.NewReader("pwned")); err == nil {
		t.Fatal("upload through symlink out of the root: want error")
	}
	if got, _ := os.ReadFile(outside); string(got) != "secret" {
		t.Fatalf("outside file changed through symlink: %q", got)
	}
	rc, err := f.Download(ctx, "in/a.txt")
	if err != nil {
		t.Fatal(err)
	}
	rc.Close()
}
