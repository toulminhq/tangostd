//ff:func feature=errors type=model control=sequence
//ff:what TestWithDetailsNilSafe — WithDetails가 nil을 그대로 돌려주는지 검증
package errors

import "testing"

func TestWithDetailsNilSafe(t *testing.T) {
	if got := WithDetails(nil, map[string]any{"x": 1}); got != nil {
		t.Fatalf("expected nil, got %+v", got)
	}
}
