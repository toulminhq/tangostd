//ff:func feature=file type=util control=sequence
//ff:what TestS3FileUpload — PUTs /bucket/key with the body; an S3 error response passes through
package file

import (
	"context"
	"io"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
)

func TestS3FileUpload(t *testing.T) {
	var method, path, body string
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		b, _ := io.ReadAll(r.Body)
		method, path, body = r.Method, r.URL.Path, string(b)
		w.WriteHeader(http.StatusOK)
	}))
	defer srv.Close()
	f := NewS3File(newTestS3Client(srv.URL), "bkt")
	if err := f.Upload(context.Background(), "a/b.txt", strings.NewReader("hello")); err != nil {
		t.Fatal(err)
	}
	if method != http.MethodPut || path != "/bkt/a/b.txt" || !strings.Contains(body, "hello") {
		t.Fatalf("got %s %s %q", method, path, body)
	}
	bad := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.WriteHeader(http.StatusForbidden)
	}))
	defer bad.Close()
	if err := NewS3File(newTestS3Client(bad.URL), "bkt").Upload(context.Background(), "k", strings.NewReader("x")); err == nil {
		t.Fatal("403: want error")
	}
}
