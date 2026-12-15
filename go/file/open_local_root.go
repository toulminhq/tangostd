//ff:func feature=file type=util control=sequence
//ff:what openLocalRoot — 키가 루트 아래 상대 경로인지 확인하고(아니면 bad_request) 루트를 os.Root 로 연다 (create 면 루트를 먼저 만든다)
package file

import (
	"os"
	"path/filepath"

	toulminerrors "github.com/toulminhq/tangostd/go/errors"
)

// openLocalRoot checks that key names a path inside the root — a relative
// path without ".." escapes (filepath.IsLocal), else a bad_request ServiceError — and
// opens root as an *os.Root, so a symlink inside the root cannot lead out of
// it either. It returns the root and key in OS form. With create the root
// directory is made first (Upload); without it a missing root is the
// fs.ErrNotExist of os.OpenRoot.
func openLocalRoot(root, key string, create bool) (*os.Root, string, error) {
	name := filepath.FromSlash(key)
	if !filepath.IsLocal(name) {
		return nil, "", &toulminerrors.ServiceError{Code: "bad_request", Message: "invalid file key"}
	}
	if create {
		if err := os.MkdirAll(root, 0o755); err != nil {
			return nil, "", err
		}
	}
	r, err := os.OpenRoot(root)
	if err != nil {
		return nil, "", err
	}
	return r, name, nil
}
