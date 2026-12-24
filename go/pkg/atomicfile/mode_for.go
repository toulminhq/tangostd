//ff:func feature=atomicfile type=util control=sequence
//ff:what modeFor — 결과 파일의 권한: 이미 있는 일반 파일이면 그 권한, 없으면 perm
package atomicfile

import (
	"errors"
	"io/fs"
	"os"
)

// modeFor returns the permission bits the file at path is to have. A symbolic
// link is followed, so replacing a link to a private file does not make its
// content readable by others.
func modeFor(path string, perm fs.FileMode) (fs.FileMode, error) {
	info, err := os.Stat(path)
	if errors.Is(err, fs.ErrNotExist) {
		return perm, nil
	}
	if err != nil {
		return 0, err
	}
	if !info.Mode().IsRegular() {
		return perm, nil
	}
	return info.Mode().Perm(), nil
}
