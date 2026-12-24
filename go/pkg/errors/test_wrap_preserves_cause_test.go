//ff:func feature=errors type=model control=sequence
//ff:what TestWrapPreservesCause — Wrap이 원인을 보존해 errors.Is가 통하는지 검증
package errors

import (
	stderrors "errors"
	"testing"
)

func TestWrapPreservesCause(t *testing.T) {
	root := stderrors.New("root cause")
	e := Wrap(500, "internal_error", "Internal error", root)
	if !stderrors.Is(e, root) {
		t.Fatalf("errors.Is failed to unwrap to root")
	}
}
