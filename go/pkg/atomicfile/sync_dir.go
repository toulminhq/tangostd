//ff:func feature=atomicfile type=util control=sequence
//ff:what syncDir — 이름을 바꾼 뒤 폴더를 fsync한다. 폴더 fsync를 지원하지 않는 파일 시스템이면 조용히 넘어간다
package atomicfile

import (
	"errors"
	"fmt"
	"os"
	"syscall"
)

// syncDir syncs dir, the folder path was just renamed into. A nil dir and a
// file system that cannot sync a folder are not errors.
func syncDir(dir *os.File, path string) error {
	if dir == nil {
		return nil
	}
	err := dir.Sync()
	if err == nil || errors.Is(err, syscall.EINVAL) || errors.Is(err, errors.ErrUnsupported) {
		return nil
	}
	return fmt.Errorf("%s is replaced, but its folder could not be synced: %w", path, err)
}
