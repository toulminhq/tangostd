//ff:func feature=errors type=model control=sequence
//ff:what TestServiceErrorUnwrap — Unwrap이 Cause를 그대로 돌려준다(없으면 nil)
package errors

import (
	stderrors "errors"
	"testing"
)

// TestServiceErrorUnwrap covers ServiceError.Unwrap with and without a cause.
func TestServiceErrorUnwrap(t *testing.T) {
	root := stderrors.New("root cause")
	if got := (&ServiceError{Cause: root}).Unwrap(); got != root {
		t.Errorf("Unwrap = %v, want %v", got, root)
	}
	if got := (&ServiceError{}).Unwrap(); got != nil {
		t.Errorf("Unwrap without cause = %v, want nil", got)
	}
}
