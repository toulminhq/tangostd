//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what handWritten — 폴더 항목 중 손으로 쓴 Go 파일(.go, _test.go·_gen.go 아님)의 경로
package diagnostic

import (
	"os"
	"path/filepath"
	"strings"
)

// handWritten returns the paths of the hand-written Go files among
// entries of dir: .go files that are neither tests nor generated (_gen.go).
func handWritten(dir string, entries []os.DirEntry) []string {
	var paths []string
	for _, e := range entries {
		name := e.Name()
		if e.IsDir() || !strings.HasSuffix(name, ".go") || strings.HasSuffix(name, "_test.go") || strings.HasSuffix(name, "_gen.go") {
			continue
		}
		paths = append(paths, filepath.Join(dir, name))
	}
	return paths
}
