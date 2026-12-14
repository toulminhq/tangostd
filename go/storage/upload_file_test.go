//ff:func feature=storage type=util control=iteration dimension=1
//ff:what TestUploadFile — PUTs data and outputs endpoint- or AWS-style URL; input, client, S3 and output errors pass through
package storage

import (
	"io"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestUploadFile(t *testing.T) {
	isolateAWSEnv(t)
	var path, ctype, body string
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		b, _ := io.ReadAll(r.Body)
		path, ctype, body = r.URL.Path, r.Header.Get("Content-Type"), string(b)
		if r.URL.Path == "/bkt/denied" {
			w.WriteHeader(http.StatusForbidden)
		}
	}))
	defer srv.Close()
	ctx := toulmin.NewContext()
	bucket := toulmin.InSpec{Name: "bucket", Value: "bkt"}
	key := toulmin.InSpec{Name: "key", Value: "a/b.png"}
	data := toulmin.InSpec{Name: "data", Value: []byte("PNG")}
	ctypeIn := toulmin.InSpec{Name: "content-type", Value: "image/png"}
	endpoint := toulmin.InSpec{Name: "endpoint", Value: srv.URL}
	region := toulmin.InSpec{Name: "region", Value: "us-east-1"}
	out := toulmin.OutSpec{Name: "url", Path: []string{"url"}}
	if err := UploadFile(ctx, toulmin.Backing{bucket, key, data, ctypeIn, endpoint, region, out}); err != nil {
		t.Fatal(err)
	}
	if v, _ := ctx.Get("url"); v != srv.URL+"/bkt/a/b.png" || path != "/bkt/a/b.png" || ctype != "image/png" || !strings.Contains(body, "PNG") {
		t.Fatalf("url %v, request %s %s %q", v, path, ctype, body)
	}
	t.Setenv("AWS_ENDPOINT_URL_S3", srv.URL)
	if err := UploadFile(ctx, toulmin.Backing{bucket, key, data, ctypeIn, region, out}); err != nil {
		t.Fatal(err)
	}
	if v, _ := ctx.Get("url"); v != "https://bkt.s3.us-east-1.amazonaws.com/a/b.png" {
		t.Fatalf("AWS url %v", v)
	}
	all := toulmin.Backing{bucket, key, data, ctypeIn, endpoint, region}
	for i := range all {
		if i == 4 {
			continue
		}
		missing := append(append(toulmin.Backing{}, all[:i]...), all[i+1:]...)
		if err := UploadFile(ctx, missing); err == nil {
			t.Fatalf("missing input %d: want error", i)
		}
	}
	if err := UploadFile(ctx, toulmin.Backing{bucket, key, data, ctypeIn, toulmin.InSpec{Name: "endpoint", Value: int64(1)}, region}); err == nil {
		t.Fatal("mistyped endpoint: want error")
	}
	if err := UploadFile(ctx, toulmin.Backing{bucket, toulmin.InSpec{Name: "key", Value: "denied"}, data, ctypeIn, endpoint, region}); err == nil {
		t.Fatal("403: want error")
	}
	if err := UploadFile(ctx, toulmin.Backing{bucket, key, data, ctypeIn, endpoint, region, toulmin.OutSpec{Name: "url"}}); err == nil {
		t.Fatal("bad out path: want error")
	}
	t.Setenv("AWS_PROFILE", "no-such-profile")
	if err := UploadFile(ctx, all); err == nil {
		t.Fatal("client setup: want error")
	}
}
