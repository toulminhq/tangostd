//ff:func feature=file type=util control=sequence
//ff:what isNotFound — whether a backend error means the file is missing (fs.ErrNotExist, S3 NoSuchKey, HTTP 404)
package file

import (
	"errors"
	"io/fs"

	"github.com/aws/aws-sdk-go-v2/service/s3/types"
)

// isNotFound reports whether err is a backend "not found": fs.ErrNotExist
// (local), *types.NoSuchKey, an API error coded NoSuchKey (DeleteObject has no
// modeled errors) or an HTTP 404 response error (S3).
func isNotFound(err error) bool {
	var noSuchKey *types.NoSuchKey
	var resp interface{ HTTPStatusCode() int }
	var api interface{ ErrorCode() string }
	return errors.Is(err, fs.ErrNotExist) || errors.As(err, &noSuchKey) ||
		(errors.As(err, &api) && api.ErrorCode() == "NoSuchKey") ||
		(errors.As(err, &resp) && resp.HTTPStatusCode() == 404)
}
