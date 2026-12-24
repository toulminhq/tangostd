//ff:func feature=atomicfile type=util control=sequence
//ff:what WriteFileAfter — 임시 파일을 다 쓴 뒤 before를 부르고, before가 성공했을 때만 이름을 바꿔 놓는다
package atomicfile

import (
	"io/fs"
	"os"
	"path/filepath"
)

// WriteFileAfter is WriteFile with a step in the middle: before runs once,
// when data is complete and synced in the temporary file and path is still
// untouched. When before returns an error, path stays as it was and
// WriteFileAfter returns that error. before is not called when the temporary
// file cannot be written.
//
// It is for work that must not happen unless the bytes are safely on disk,
// and without which path must not change, such as a database commit. The
// rename can still fail after before has succeeded; a caller that has to tell
// the two apart records in before that it succeeded.
func WriteFileAfter(path string, data []byte, perm fs.FileMode, before func() error) (err error) {
	mode, err := modeFor(path, perm)
	if err != nil {
		return err
	}
	// Opened first, so that a folder that cannot be synced is an error
	// while nothing has changed yet.
	dir, err := openDir(filepath.Dir(path))
	if err != nil {
		return err
	}
	defer dir.Close() // a nil *os.File only returns an error
	tmp, err := writeTemp(filepath.Dir(path), data, mode)
	if err != nil {
		return err
	}
	placed := false
	defer func() {
		if !placed {
			err = removeTemp(tmp, err)
		}
	}()
	if err := before(); err != nil {
		return err
	}
	if err := os.Rename(tmp, path); err != nil {
		return err
	}
	placed = true
	return syncDir(dir, path)
}
