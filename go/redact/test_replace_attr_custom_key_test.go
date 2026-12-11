//ff:func feature=redact type=util control=sequence
//ff:what TestReplaceAttrCustomKey — 사용자 지정 키 집합만 마스킹하는지 검증
package redact

import (
	"log/slog"
	"testing"
)

func TestReplaceAttrCustomKey(t *testing.T) {
	keys := map[string]bool{"national_id": true}
	fn := ReplaceAttr(keys)
	got := fn(nil, slog.String("national_id", "123-45-6789"))
	if got.Value.String() != Redacted {
		t.Fatalf("national_id not masked: %v", got.Value)
	}
	got2 := fn(nil, slog.String("password", "x")) // not in custom map
	if got2.Value.String() != "x" {
		t.Fatalf("password unexpectedly masked with custom map: %v", got2.Value)
	}
}
