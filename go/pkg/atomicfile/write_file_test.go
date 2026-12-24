//ff:func feature=atomicfile type=util control=sequence
//ff:what TestWriteFile — 새 파일은 umask와 관계없이 준 권한, 있던 파일은 내용만 바뀌고 권한 유지, 임시 파일이 남지 않음
package atomicfile

import (
	"path/filepath"
	"testing"
)

func TestWriteFile(t *testing.T) {
	dir := t.TempDir()
	p := filepath.Join(dir, "a.md")
	// 0666 loses bits to any usual umask, so this also shows it is not applied.
	if err := WriteFile(p, []byte("first, longer"), 0o666); err != nil {
		t.Fatal(err)
	}
	wantFile(t, p, "first, longer", 0o666)
	if err := WriteFile(p, []byte("second"), 0o600); err != nil {
		t.Fatal(err)
	}
	wantFile(t, p, "second", 0o666)
	if err := WriteFile(p, nil, 0o600); err != nil {
		t.Fatal(err)
	}
	wantFile(t, p, "", 0o666)
	wantNames(t, dir, "a.md")
}
