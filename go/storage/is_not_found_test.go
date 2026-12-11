//ff:func feature=storage type=util control=iteration dimension=1
//ff:what TestIsNotFound — NoSuchKey (typed or coded) and HTTP 404 are not-found; other errors and nil are not
package storage

import (
	"errors"
	"net/http"
	"testing"

	awshttp "github.com/aws/aws-sdk-go-v2/aws/transport/http"
	"github.com/aws/aws-sdk-go-v2/service/s3/types"
	"github.com/aws/smithy-go"
	smithyhttp "github.com/aws/smithy-go/transport/http"
)

func TestIsNotFound(t *testing.T) {
	status := func(code int) error {
		return &awshttp.ResponseError{ResponseError: &smithyhttp.ResponseError{
			Response: &smithyhttp.Response{Response: &http.Response{StatusCode: code}}, Err: errors.New("x")}}
	}
	for _, err := range []error{&types.NoSuchKey{}, &smithy.GenericAPIError{Code: "NoSuchKey"}, status(404)} {
		if !isNotFound(err) {
			t.Fatalf("want not-found: %v", err)
		}
	}
	for _, err := range []error{nil, errors.New("other"), &smithy.GenericAPIError{Code: "AccessDenied"}, status(403)} {
		if isNotFound(err) {
			t.Fatalf("want not not-found: %v", err)
		}
	}
}
