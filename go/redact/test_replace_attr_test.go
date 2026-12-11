//ff:func feature=redact type=util control=sequence
//ff:what TestReplaceAttrMasksSensitiveKey — 민감 키를 REDACTED로 바꾸는지 검증
package redact

import (
	"log/slog"
	"testing"
)

func TestReplaceAttrMasksSensitiveKey(t *testing.T) {
	fn := ReplaceAttr(DefaultKeys)
	got := fn(nil, slog.String("password", "plaintext"))
	if got.Value.String() != Redacted {
		t.Fatalf("password not masked: %v", got.Value)
	}
}
