//ff:func feature=redact type=util control=sequence
//ff:what TestReplaceAttrMasksUppercaseKey — 대문자 키도 마스킹하는지 검증
package redact

import (
	"log/slog"
	"testing"
)

func TestReplaceAttrMasksUppercaseKey(t *testing.T) {
	fn := ReplaceAttr(DefaultKeys)
	got := fn(nil, slog.String("Authorization", "Bearer xxx"))
	if got.Value.String() != Redacted {
		t.Fatalf("Authorization not masked: %v", got.Value)
	}
}
