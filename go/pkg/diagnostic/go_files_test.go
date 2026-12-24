//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what goFiles — 폴더들의 손으로 쓴 Go 파일을 모으고 못 읽는 폴더는 오류로 모은다
package diagnostic

import (
	"os"
	"path/filepath"
	"reflect"
	"testing"
)

func TestGoFiles(t *testing.T) {
	dir := t.TempDir()
	for _, name := range []string{"b.go", "a.go", "a_test.go", "codes_gen.go", "x.yaml"} {
		if err := os.WriteFile(filepath.Join(dir, name), nil, 0o644); err != nil {
			t.Fatal(err)
		}
	}
	var errs []error
	got := goFiles([]string{dir, filepath.Join(dir, "none")}, &errs)
	want := []string{filepath.Join(dir, "a.go"), filepath.Join(dir, "b.go")}
	if !reflect.DeepEqual(got, want) || len(errs) != 1 {
		t.Errorf("got %v, errs %v", got, errs)
	}
}
