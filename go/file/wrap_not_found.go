//ff:func feature=file type=util control=sequence
//ff:what wrapNotFound — turns a backend "not found" error into a 404 ServiceError; other errors pass through
package file

import toulminerrors "github.com/toulminhq/tangostd/go/errors"

// wrapNotFound wraps err as errors.Wrap(404, "not_found", "file not found",
// err) when the backend reports a missing file (see isNotFound). Any other
// error is returned unchanged.
func wrapNotFound(err error) error {
	if isNotFound(err) {
		return toulminerrors.Wrap(404, "not_found", "file not found", err)
	}
	return err
}
