//ff:func feature=atomicfile type=util control=sequence
//ff:what TestWriteFileFull — 내용을 쓰다 실패하면(RLIMIT_FSIZE로 흉내) before를 부르지 않고 원래 파일을 두고 임시 파일을 지운다
package atomicfile

import (
	"errors"
	"os"
	"os/signal"
	"path/filepath"
	"syscall"
	"testing"
)

func TestWriteFileFull(t *testing.T) {
	dir := t.TempDir()
	p := filepath.Join(dir, "a")
	if err := os.WriteFile(p, []byte("old"), 0o644); err != nil {
		t.Fatal(err)
	}
	// Ignored, SIGXFSZ lets the write return EFBIG instead of killing the test.
	signal.Ignore(syscall.SIGXFSZ)
	defer signal.Reset(syscall.SIGXFSZ)
	var limit syscall.Rlimit
	if err := syscall.Getrlimit(syscall.RLIMIT_FSIZE, &limit); err != nil {
		t.Fatal(err)
	}
	if err := syscall.Setrlimit(syscall.RLIMIT_FSIZE, &syscall.Rlimit{Cur: 1, Max: limit.Max}); err != nil {
		t.Fatal(err)
	}
	called := false
	err := WriteFileAfter(p, []byte("new content"), 0o644, func() error { called = true; return nil })
	if rerr := syscall.Setrlimit(syscall.RLIMIT_FSIZE, &limit); rerr != nil {
		t.Fatal(rerr)
	}
	if !errors.Is(err, syscall.EFBIG) || called {
		t.Fatalf("err = %v, before called = %v; want EFBIG, false", err, called)
	}
	wantFile(t, p, "old", 0o644)
	wantNames(t, dir, "a")
}
