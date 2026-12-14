//ff:func feature=storage type=util control=iteration dimension=1
//ff:what TestDeleteFile — DELETEs bucket/key; a missing key is success; input, client and S3 errors pass through
package storage

import (
	"net/http"
	"net/http/httptest"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestDeleteFile(t *testing.T) {
	isolateAWSEnv(t)
	var method, path string
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		method, path = r.Method, r.URL.Path
		if r.URL.Path == "/bkt/gone" {
			w.WriteHeader(http.StatusNotFound)
			return
		}
		if r.URL.Path == "/bkt/denied" {
			w.WriteHeader(http.StatusForbidden)
			return
		}
		w.WriteHeader(http.StatusNoContent)
	}))
	defer srv.Close()
	ctx := toulmin.NewContext()
	bucket := toulmin.InSpec{Name: "bucket", Value: "bkt"}
	key := toulmin.InSpec{Name: "key", Value: "a.txt"}
	endpoint := toulmin.InSpec{Name: "endpoint", Value: srv.URL}
	region := toulmin.InSpec{Name: "region", Value: "us-east-1"}
	all := toulmin.Backing{bucket, key, endpoint, region}
	if err := DeleteFile(ctx, all); err != nil {
		t.Fatal(err)
	}
	if method != http.MethodDelete || path != "/bkt/a.txt" {
		t.Fatalf("request %s %s", method, path)
	}
	for _, missing := range []toulmin.Backing{{key, endpoint, region}, {bucket, endpoint, region}, {bucket, key, endpoint}} {
		if err := DeleteFile(ctx, missing); err == nil {
			t.Fatalf("missing input in %v: want error", missing)
		}
	}
	if err := DeleteFile(ctx, toulmin.Backing{bucket, key, toulmin.InSpec{Name: "endpoint", Value: int64(1)}, region}); err == nil {
		t.Fatal("mistyped endpoint: want error")
	}
	if err := DeleteFile(ctx, toulmin.Backing{bucket, toulmin.InSpec{Name: "key", Value: "gone"}, endpoint, region}); err != nil {
		t.Fatalf("missing key must be success: %v", err)
	}
	if err := DeleteFile(ctx, toulmin.Backing{bucket, toulmin.InSpec{Name: "key", Value: "denied"}, endpoint, region}); err == nil {
		t.Fatal("403: want error")
	}
	t.Setenv("AWS_PROFILE", "no-such-profile")
	if err := DeleteFile(ctx, all); err == nil {
		t.Fatal("client setup: want error")
	}
}
