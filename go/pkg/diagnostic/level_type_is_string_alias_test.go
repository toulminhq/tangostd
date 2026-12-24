//ff:func feature=diagnostic type=test control=sequence
//ff:what Level is string alias — string ↔ Level 왕복 변환 검증
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

// TestLevel_TypeIsStringAlias verifies that Level is convertible to and from string.
func TestLevel_TypeIsStringAlias(t *testing.T) {
	l := diagnostic.LevelCheck
	if string(l) != "check" {
		t.Errorf("string(LevelCheck): want %q, got %q", "check", string(l))
	}

	custom := diagnostic.Level("info")
	if string(custom) != "info" {
		t.Errorf("Level(\"INFO\"): round-trip failed, got %q", string(custom))
	}
}
