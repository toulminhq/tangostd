//ff:func feature=redact type=util control=iteration dimension=1
//ff:what TestDefaultKeysKebab — TANGO kebab-case 비밀 키·쿠키·ID 토큰은 가려지고, 평범한 키는 그대로다
package redact

import (
	"log/slog"
	"testing"
)

func TestDefaultKeysKebab(t *testing.T) {
	fn := ReplaceAttr(DefaultKeys)
	for _, k := range []string{"refresh-token", "Access-Token", "password-hash", "secret-enc", "id-token", "id_token", "client_secret", "Cookie", "Set-Cookie", "private-key"} {
		if got := fn(nil, slog.String(k, "v")); got.Value.String() != Redacted {
			t.Errorf("%s not redacted: %v", k, got.Value)
		}
	}
	for _, k := range []string{"user-id", "email", "op"} {
		if got := fn(nil, slog.String(k, "v")); got.Value.String() != "v" {
			t.Errorf("%s redacted", k)
		}
	}
}
