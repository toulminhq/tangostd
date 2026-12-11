//ff:func feature=file type=util control=sequence
//ff:what TestS3FileDownload — GETs /bucket/key and returns the body; an S3 error response passes through
package file

import (
	"context"
	"io"
	"net/http"
	"net/http/httptest"
	"testing"
)

func TestS3FileDownload(t *testing.T) {
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Method != http.MethodGet || r.URL.Path != "/bkt/a.txt" {
			w.WriteHeader(http.StatusNotFound)
			return
		}
		_, _ = io.WriteString(w, "hello")
	}))
	defer srv.Close()
	f := NewS3File(newTestS3Client(srv.URL), "bkt")
	rc, err := f.Download(context.Background(), "a.txt")
	if err != nil {
		t.Fatal(err)
	}
	got, _ := io.ReadAll(rc)
	rc.Close()
	if string(got) != "hello" {
		t.Fatalf("got %q", got)
	}
	if _, err := f.Download(context.Background(), "missing.txt"); err == nil {
		t.Fatal("404: want error")
	}
}
