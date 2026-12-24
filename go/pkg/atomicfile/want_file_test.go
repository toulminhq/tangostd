//ff:func feature=atomicfile type=util control=sequence
//ff:what wantFile — 시험 도우미: 파일의 내용과 권한이 기대와 같은지 본다(Windows는 권한을 보지 않음)
package atomicfile

import (
	"io/fs"
	"os"
	"runtime"
	"testing"
)

func wantFile(t *testing.T, path, data string, mode fs.FileMode) {
	t.Helper()
	got, err := os.ReadFile(path)
	if err != nil || string(got) != data {
		t.Fatalf("%s = %q, %v; want %q", path, got, err, data)
	}
	info, err := os.Lstat(path)
	if err != nil {
		t.Fatal(err)
	}
	if !info.Mode().IsRegular() {
		t.Fatalf("%s is %v, want a regular file", path, info.Mode())
	}
	if runtime.GOOS != "windows" && info.Mode().Perm() != mode {
		t.Fatalf("%s has mode %o, want %o", path, info.Mode().Perm(), mode)
	}
}
