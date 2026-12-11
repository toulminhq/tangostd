//ff:func feature=file type=util control=sequence
//ff:what localFile.Delete — removes the file at root/key; an already missing file is success (키가 루트 밖이면 400)
package file

import "context"

// Delete removes root/key through os.Root. A file (or root) that does not
// exist is not an error: deleting is idempotent (HTTP 204 either way). A key
// that is absolute or climbs out of the root is a 400 error.
func (f *localFile) Delete(_ context.Context, key string) error {
	r, name, err := openLocalRoot(f.root, key, false)
	if err == nil {
		defer r.Close()
		err = r.Remove(name)
	}
	if isNotFound(err) {
		return nil
	}
	return err
}
