//ff:func feature=atomicfile type=util control=iteration dimension=1
//ff:what TestWriteFileConcurrent — 같은 대상에 동시에 써도 모두 성공하고, 결과는 그중 하나의 온전한 내용이며 임시 파일이 남지 않는다
package atomicfile

import (
	"bytes"
	"os"
	"path/filepath"
	"testing"
)

func TestWriteFileConcurrent(t *testing.T) {
	const writers, size = 16, 100_000
	dir := t.TempDir()
	p := filepath.Join(dir, "a")
	errs := make(chan error, writers)
	for i := range writers {
		go func() { errs <- WriteFile(p, bytes.Repeat([]byte{byte('a' + i)}, size), 0o644) }()
	}
	for range writers {
		if err := <-errs; err != nil {
			t.Error(err)
		}
	}
	got, err := os.ReadFile(p)
	if err != nil {
		t.Fatal(err)
	}
	if len(got) != size || !bytes.Equal(got, bytes.Repeat(got[:1], size)) {
		t.Fatalf("mixed or partial content, %d bytes", len(got))
	}
	wantNames(t, dir, "a")
}
