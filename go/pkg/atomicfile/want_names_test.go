//ff:func feature=atomicfile type=util control=iteration dimension=1
//ff:what wantNames — 시험 도우미: 폴더에 기대한 이름만 있는지 본다(임시 파일이 남았으면 실패)
package atomicfile

import (
	"os"
	"slices"
	"testing"
)

func wantNames(t *testing.T, dir string, want ...string) {
	t.Helper()
	entries, err := os.ReadDir(dir)
	if err != nil {
		t.Fatal(err)
	}
	got := []string{}
	for _, e := range entries {
		got = append(got, e.Name())
	}
	if !slices.Equal(got, want) {
		t.Fatalf("%s holds %q, want %q", dir, got, want)
	}
}
