//ff:func feature=atomicfile type=util control=iteration dimension=1
//ff:what TestWriteFileLockedDir — 쓰기 금지 폴더와 읽을 수 없어 fsync할 수 없는 폴더에서는 오류이고 원래 파일은 그대로다(root와 Windows는 건너뜀)
package atomicfile

import (
	"io/fs"
	"os"
	"path/filepath"
	"runtime"
	"testing"
)

func TestWriteFileLockedDir(t *testing.T) {
	if runtime.GOOS == "windows" || os.Geteuid() == 0 {
		t.Skip("folder permissions do not stop this user")
	}
	for _, mode := range []fs.FileMode{0o500, 0o300} {
		dir := t.TempDir()
		p := filepath.Join(dir, "a")
		if err := os.WriteFile(p, []byte("old"), 0o644); err != nil {
			t.Fatal(err)
		}
		if err := os.Chmod(dir, mode); err != nil {
			t.Fatal(err)
		}
		err := WriteFile(p, []byte("new"), 0o644)
		if cerr := os.Chmod(dir, 0o700); cerr != nil {
			t.Fatal(cerr)
		}
		if err == nil {
			t.Fatalf("folder mode %o: want an error", mode)
		}
		wantFile(t, p, "old", 0o644)
		wantNames(t, dir, "a")
	}
}
