//ff:func feature=file type=util control=iteration dimension=1
//ff:what TestIsNotFound — fs.ErrNotExist, NoSuchKey (typed or coded) and S3 404 are not-found; other errors and nil are not
package file

import (
	"context"
	"errors"
	"fmt"
	"io/fs"
	"net/http"
	"net/http/httptest"
	"testing"

	"github.com/aws/aws-sdk-go-v2/service/s3/types"
	"github.com/aws/smithy-go"
)

func TestIsNotFound(t *testing.T) {
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path == "/bkt/gone" {
			w.WriteHeader(http.StatusNotFound)
			return
		}
		w.WriteHeader(http.StatusForbidden)
	}))
	defer srv.Close()
	f := NewS3File(newTestS3Client(srv.URL), "bkt")
	s3Err := func(key string) error {
		_, err := f.Download(context.Background(), key)
		return err
	}
	for _, err := range []error{fmt.Errorf("x: %w", fs.ErrNotExist), &types.NoSuchKey{}, &smithy.GenericAPIError{Code: "NoSuchKey"}, s3Err("gone")} {
		if !isNotFound(err) {
			t.Fatalf("want not-found: %v", err)
		}
	}
	for _, err := range []error{nil, errors.New("other"), &smithy.GenericAPIError{Code: "AccessDenied"}, s3Err("denied")} {
		if isNotFound(err) {
			t.Fatalf("want not not-found: %v", err)
		}
	}
}
