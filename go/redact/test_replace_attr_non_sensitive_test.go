//ff:func feature=redact type=util control=sequence
//ff:what TestReplaceAttrPreservesNonSensitive — 민감하지 않은 키는 그대로 두는지 검증
package redact

import (
	"log/slog"
	"testing"
)

func TestReplaceAttrPreservesNonSensitive(t *testing.T) {
	fn := ReplaceAttr(DefaultKeys)
	got := fn(nil, slog.String("op", "Login"))
	if got.Value.String() != "Login" {
		t.Fatalf("op mangled: %v", got.Value)
	}
}
