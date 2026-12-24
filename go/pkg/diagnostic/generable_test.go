//ff:func feature=diagnostic type=test control=sequence
//ff:what Generable — lint만 있으면 생성 가능, check가 하나라도 있으면 불가
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestGenerable(t *testing.T) {
	lint := diagnostic.Diagnostic{Level: diagnostic.LevelLint}
	if !diagnostic.Generable(nil) || !diagnostic.Generable([]diagnostic.Diagnostic{lint}) {
		t.Error("lint must not block generation")
	}
	if diagnostic.Generable([]diagnostic.Diagnostic{lint, {Level: diagnostic.LevelCheck}}) {
		t.Error("check must block generation")
	}
}
