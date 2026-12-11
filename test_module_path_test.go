//ff:func feature=rules type=util control=iteration dimension=1
//ff:what modulePath — 저장소 루트 go.mod 의 module 경로를 읽는다
package tangostd

import (
	"os"
	"strings"
	"testing"
)

// modulePath returns the module path declared in ./go.mod (the test runs
// in the repository root).
func modulePath(t *testing.T) string {
	t.Helper()
	data, err := os.ReadFile("go.mod")
	if err != nil {
		t.Fatal(err)
	}
	for _, line := range strings.Split(string(data), "\n") {
		if rest, ok := strings.CutPrefix(strings.TrimSpace(line), "module "); ok {
			return strings.TrimSpace(rest)
		}
	}
	t.Fatal("go.mod: no module line")
	return ""
}
