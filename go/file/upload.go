//ff:func feature=file type=util control=sequence
//ff:what Upload — do: stores body under key in the default FileModel and outputs the key
package file

import (
	"strings"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// Upload is the file-upload do (@func upload): it stores body under key in
// the FileModel set by Init and writes key to the "key" output. A missing
// input or a storage failure is returned as an error.
// Calling it before Init (no model configured) returns an error.
func Upload(ctx toulmin.Context, backing toulmin.Backing) error {
	key, err := toulmin.Arg[string](ctx, backing, "key")
	if err != nil {
		return err
	}
	body, err := toulmin.Arg[string](ctx, backing, "body")
	if err != nil {
		return err
	}
	model, err := requireModel()
	if err != nil {
		return err
	}
	if err := model.Upload(toulmin.GoContext(ctx), key, strings.NewReader(body)); err != nil {
		return err
	}
	return backing.Set(ctx, "key", key)
}
