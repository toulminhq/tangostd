//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what handWritten — 폴더·시험·생성·Go 아닌 파일을 빼고 손으로 쓴 .go만 고른다
package diagnostic

import (
	"os"
	"path/filepath"
	"reflect"
	"testing"
)

func TestHandWritten(t *testing.T) {
	dir := t.TempDir()
	for _, name := range []string{"a.go", "a_test.go", "codes_gen.go", "README.md"} {
		if err := os.WriteFile(filepath.Join(dir, name), nil, 0o644); err != nil {
			t.Fatal(err)
		}
	}
	if err := os.Mkdir(filepath.Join(dir, "sub.go"), 0o755); err != nil {
		t.Fatal(err)
	}
	entries, _ := os.ReadDir(dir)
	if got := handWritten("d", entries); !reflect.DeepEqual(got, []string{filepath.Join("d", "a.go")}) {
		t.Errorf("got %v", got)
	}
}
