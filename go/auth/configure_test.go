//ff:func feature=auth type=util control=sequence
//ff:what TestConfigure — Configure 가 전역 설정을 바꾸고 다음 호출이 덮어쓴다
package auth

import (
	"testing"
	"time"
)

func TestConfigure(t *testing.T) {
	t.Cleanup(func() { Configure(Config{}) })
	Configure(Config{SecretEnv: "A", AccessTTL: time.Minute, Mode: "cookie"})
	if got := currentConfig(); got.SecretEnv != "A" || got.AccessTTL != time.Minute || got.Mode != "cookie" {
		t.Fatalf("got %+v", got)
	}
	Configure(Config{SecretEnv: "B"})
	if got := currentConfig(); got.SecretEnv != "B" || got.Mode != "" {
		t.Fatalf("last write must win, got %+v", got)
	}
}
