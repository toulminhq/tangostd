//ff:func feature=atomicfile type=util control=sequence
//ff:what writeTemp — dir에 고유한 숨김 임시 파일(.tmp-<난수>)을 만들어 다 쓰고 권한을 맞추고 fsync한 뒤 닫는다. 실패하면 지운다
package atomicfile

import (
	"io/fs"
	"os"
)

// tempPattern names the temporary files: hidden, unique, and without the
// target's extension, so folder watchers do not take one for a document.
// README.md documents the prefix: callers clean up after a killed process by it.
const tempPattern = ".tmp-*"

// writeTemp writes data to a new temporary file in dir with permission bits
// mode, syncs and closes it, and returns its path. It leaves no file on error.
func writeTemp(dir string, data []byte, mode fs.FileMode) (string, error) {
	f, err := os.CreateTemp(dir, tempPattern)
	if err != nil {
		return "", err
	}
	_, err = f.Write(data)
	if err == nil {
		err = f.Chmod(mode)
	}
	if err == nil {
		err = f.Sync()
	}
	if cerr := f.Close(); err == nil {
		err = cerr
	}
	if err != nil {
		return "", removeTemp(f.Name(), err)
	}
	return f.Name(), nil
}
