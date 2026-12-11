//ff:func feature=file type=util control=sequence
//ff:what localFile.Download — opens the file at root/key (키가 루트 밖이면 400)
package file

import (
	"context"
	"io"
)

// Download opens root/key through os.Root. A key that is absolute or climbs
// out of the root is a 400 error; a symlink leading out of the root is an
// error too.
func (f *localFile) Download(_ context.Context, key string) (io.ReadCloser, error) {
	r, name, err := openLocalRoot(f.root, key, false)
	if err != nil {
		return nil, err
	}
	defer r.Close()
	return r.Open(name)
}
