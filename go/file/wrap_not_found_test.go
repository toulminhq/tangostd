//ff:func feature=file type=util control=iteration dimension=1
//ff:what TestWrapNotFound — fs.ErrNotExist, S3 NoSuchKey and S3 404 become not_found ServiceError; other errors pass through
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
	toulminerrors "github.com/toulminhq/tangostd/go/errors"
)

func TestWrapNotFound(t *testing.T) {
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/bkt/nokey":
			w.Header().Set("Content-Type", "application/xml")
			w.WriteHeader(http.StatusNotFound)
			fmt.Fprint(w, `<Error><Code>NoSuchKey</Code><Message>gone</Message></Error>`)
		case "/bkt/gone":
			w.WriteHeader(http.StatusNotFound)
		default:
			w.WriteHeader(http.StatusForbidden)
		}
	}))
	defer srv.Close()
	f := NewS3File(newTestS3Client(srv.URL), "bkt")
	s3Err := func(key string) error {
		_, err := f.Download(context.Background(), key)
		return err
	}
	noSuchKey := s3Err("nokey")
	var nsk *types.NoSuchKey
	if !errors.As(noSuchKey, &nsk) {
		t.Fatalf("S3 did not report NoSuchKey: %v", noSuchKey)
	}
	for _, err := range []error{fmt.Errorf("open: %w", fs.ErrNotExist), noSuchKey, &types.NoSuchKey{}, s3Err("gone")} {
		var se *toulminerrors.ServiceError
		got := wrapNotFound(err)
		if !errors.As(got, &se) || se.Status != 0 || se.Code != "not_found" || !errors.Is(got, err) {
			t.Fatalf("wrapNotFound(%v) = %v", err, got)
		}
	}
	for _, err := range []error{errors.New("boom"), s3Err("denied")} {
		if got := wrapNotFound(err); got != err {
			t.Fatalf("wrapNotFound(%v) = %v, want unchanged", err, got)
		}
	}
}
