//ff:func feature=atomicfile type=util control=sequence
//ff:what WriteFile — 바이트를 통째로 파일에 원자적으로 쓴다(같은 폴더의 임시 파일, fsync, 이름 바꾸기, 폴더 fsync)
package atomicfile

import "io/fs"

// WriteFile replaces path with data so that a reader, or a crash, sees either
// the old file or the whole new one. An existing regular file keeps its
// permission bits; a new file gets exactly perm (the umask is not applied).
// The folder of path must exist.
//
// On error path is as it was and no temporary file is left, with one
// exception: when only the last step fails (syncing the folder), path already
// holds data and the error says so.
func WriteFile(path string, data []byte, perm fs.FileMode) error {
	return WriteFileAfter(path, data, perm, func() error { return nil })
}
