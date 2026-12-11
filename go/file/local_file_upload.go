//ff:func feature=file type=util control=sequence
//ff:what localFile.Upload — creates parent directories, then writes body to root/key (키가 루트 밖이면 400)
package file

import (
	"context"
	"io"
	"path/filepath"
)

// Upload writes body to root/key, creating the root and the key's parent
// directories. A key that is absolute or climbs out of the root ("..") is a
// 400 error, and every path is resolved through os.Root so a symlink cannot
// escape the root either.
func (f *localFile) Upload(_ context.Context, key string, body io.Reader) error {
	r, name, err := openLocalRoot(f.root, key, true)
	if err != nil {
		return err
	}
	defer r.Close()
	if err := r.MkdirAll(filepath.Dir(name), 0o755); err != nil {
		return err
	}
	out, err := r.Create(name)
	if err != nil {
		return err
	}
	defer out.Close()
	_, err = io.Copy(out, body)
	return err
}
