//ff:func feature=file type=util control=sequence
//ff:what wrapNotFound — turns a backend "not found" error into a not_found ServiceError; other errors pass through
package file

import toulminerrors "github.com/toulminhq/tangostd/go/errors"

// wrapNotFound wraps err as a status-free not_found error (cause:
// err) when the backend reports a missing file (see isNotFound). Any other
// error is returned unchanged.
func wrapNotFound(err error) error {
	if isNotFound(err) {
		return &toulminerrors.ServiceError{Code: "not_found", Message: "file not found", Cause: err}
	}
	return err
}
