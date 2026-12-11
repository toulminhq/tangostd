//ff:func feature=file type=util control=iteration dimension=1
//ff:what TestS3FileDelete — DELETEs /bucket/key; a missing key (404/NoSuchKey) is success; other S3 errors pass through
package file

import (
	"context"
	"net/http"
	"net/http/httptest"
	"testing"
)

func TestS3FileDelete(t *testing.T) {
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path == "/bkt/gone.txt" {
			w.WriteHeader(http.StatusNotFound)
			return
		}
		if r.URL.Path == "/bkt/nosuchkey.txt" {
			w.Header().Set("Content-Type", "application/xml")
			w.WriteHeader(http.StatusBadRequest)
			w.Write([]byte(`<Error><Code>NoSuchKey</Code><Message>m</Message></Error>`))
			return
		}
		if r.Method != http.MethodDelete || r.URL.Path != "/bkt/a.txt" {
			w.WriteHeader(http.StatusForbidden)
			return
		}
		w.WriteHeader(http.StatusNoContent)
	}))
	defer srv.Close()
	f := NewS3File(newTestS3Client(srv.URL), "bkt")
	if err := f.Delete(context.Background(), "a.txt"); err != nil {
		t.Fatal(err)
	}
	for _, missing := range []string{"gone.txt", "nosuchkey.txt"} {
		if err := f.Delete(context.Background(), missing); err != nil {
			t.Fatalf("%s: missing key must be success: %v", missing, err)
		}
	}
	if err := f.Delete(context.Background(), "other.txt"); err == nil {
		t.Fatal("403: want error")
	}
}
