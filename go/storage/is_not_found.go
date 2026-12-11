//ff:func feature=storage type=util control=sequence
//ff:what isNotFound — whether an S3 error means the object is missing (NoSuchKey or HTTP 404)
package storage

import (
	"errors"

	"github.com/aws/aws-sdk-go-v2/service/s3/types"
)

// isNotFound reports whether err is *types.NoSuchKey, an API error coded
// NoSuchKey (DeleteObject has no modeled errors) or an HTTP 404 response
// error.
func isNotFound(err error) bool {
	var noSuchKey *types.NoSuchKey
	var resp interface{ HTTPStatusCode() int }
	var api interface{ ErrorCode() string }
	return errors.As(err, &noSuchKey) ||
		(errors.As(err, &api) && api.ErrorCode() == "NoSuchKey") ||
		(errors.As(err, &resp) && resp.HTTPStatusCode() == 404)
}
