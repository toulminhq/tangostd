//ff:func feature=file type=util control=sequence
//ff:what Download — do: reads key from the default FileModel and outputs its body
package file

import (
	"io"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Download is the file-download do (@func download, @error 404): it reads
// key from the FileModel set by Init and writes the content as a string to
// the "body" output. A missing file is returned as a 404 *errors.ServiceError
// (code "not_found") wrapping the backend's error; any other I/O failure is
// returned as the backend's error. Calling it before Init is an error.
func Download(ctx toulmin.Context, backing toulmin.Backing) error {
	key, err := toulmin.Arg[string](ctx, backing, "key")
	if err != nil {
		return err
	}
	model, err := requireModel()
	if err != nil {
		return err
	}
	rc, err := model.Download(toulmin.GoContext(ctx), key)
	if err != nil {
		return wrapNotFound(err)
	}
	defer rc.Close()
	data, err := io.ReadAll(rc)
	if err != nil {
		return err
	}
	return backing.Set(ctx, "body", string(data))
}
