//ff:func feature=atomicfile type=util control=sequence
//ff:what openDir — fsync할 폴더를 연다. 폴더 fsync가 없는 Windows에서는 nil
package atomicfile

import (
	"os"
	"runtime"
)

// openDir opens dir for syncDir. It returns nil on Windows, where a folder
// opened this way cannot be synced.
func openDir(dir string) (*os.File, error) {
	if runtime.GOOS == "windows" {
		return nil, nil
	}
	return os.Open(dir)
}
