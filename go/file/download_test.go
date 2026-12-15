//ff:func feature=file type=util control=sequence
//ff:what TestDownload — outputs the stored body; missing file (local, S3) is a not_found ServiceError; other errors pass through; before Init it is an error
package file

import (
	"errors"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"testing"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDownload(t *testing.T) {
	root := t.TempDir()
	if err := os.WriteFile(filepath.Join(root, "a.txt"), []byte("hello"), 0o644); err != nil {
		t.Fatal(err)
	}
	Init(NewLocalFile(root))
	ctx := toulmin.NewContext()
	key := toulmin.InSpec{Name: "key", Value: "a.txt"}
	if err := Download(ctx, toulmin.Backing{key, toulmin.OutSpec{Name: "body", Path: []string{"content"}}}); err != nil {
		t.Fatal(err)
	}
	if v, _ := ctx.Get("content"); v != "hello" {
		t.Fatalf("content = %v", v)
	}
	if err := Download(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("missing key: want error")
	}
	missing := toulmin.Backing{toulmin.InSpec{Name: "key", Value: "missing.txt"}}
	var se *toulminerrors.ServiceError
	if err := Download(ctx, missing); !errors.As(err, &se) || se.Status != 0 || se.Code != "not_found" {
		t.Fatalf("missing local file: want not_found ServiceError, got %v", err)
	}
	if err := Download(ctx, toulmin.Backing{key, toulmin.OutSpec{Name: "body"}}); err == nil {
		t.Fatal("bad out path: want error")
	}
	short := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Length", "100")
		_, _ = w.Write([]byte("abc"))
	}))
	defer short.Close()
	Init(NewS3File(newTestS3Client(short.URL), "bkt"))
	if err := Download(ctx, toulmin.Backing{key}); err == nil || errors.As(err, &se) {
		t.Fatalf("truncated body: want plain error, got %v", err)
	}
	notFound := httptest.NewServer(http.NotFoundHandler())
	defer notFound.Close()
	Init(NewS3File(newTestS3Client(notFound.URL), "bkt"))
	se = nil
	if err := Download(ctx, missing); !errors.As(err, &se) || se.Status != 0 || se.Code != "not_found" {
		t.Fatalf("missing S3 object: want not_found ServiceError, got %v", err)
	}
	Init(nil)
	if err := Download(ctx, toulmin.Backing{key}); err == nil {
		t.Fatal("before Init: want error")
	}
}
