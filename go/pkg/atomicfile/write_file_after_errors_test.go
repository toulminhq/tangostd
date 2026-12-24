//ff:func feature=atomicfile type=util control=sequence
//ff:what TestWriteFileAfterErrors — before의 오류는 그대로 돌려주고 대상을 두며, before 뒤 이름 바꾸기가 실패해도 임시 파일이 남지 않는다
package atomicfile

import (
	"errors"
	"os"
	"path/filepath"
	"testing"
)

func TestWriteFileAfterErrors(t *testing.T) {
	dir := t.TempDir()
	p := filepath.Join(dir, "a")
	if err := WriteFile(p, []byte("old"), 0o644); err != nil {
		t.Fatal(err)
	}
	refused := errors.New("refused")
	if err := WriteFileAfter(p, []byte("new"), 0o644, func() error { return refused }); err != refused {
		t.Fatalf("err = %v, want the error of before", err)
	}
	wantFile(t, p, "old", 0o644)
	wantNames(t, dir, "a")

	sub, called := filepath.Join(dir, "sub"), false
	if err := os.Mkdir(sub, 0o755); err != nil {
		t.Fatal(err)
	}
	err := WriteFileAfter(sub, []byte("new"), 0o644, func() error { called = true; return nil })
	if err == nil || !called {
		t.Fatalf("err = %v, before called = %v; want the rename to fail after before", err, called)
	}
	wantNames(t, dir, "a", "sub")
}
