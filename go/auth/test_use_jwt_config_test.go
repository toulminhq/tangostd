//ff:func feature=auth type=util control=sequence
//ff:what useJWTConfig — 시험용 JWT 비밀·TTL 설정을 걸고 시험 끝에 되돌린다
package auth

import (
	"testing"
	"time"
)

const testSecret = "test-secret-test-secret-test-secret-xx"

// useJWTConfig sets JWT_SECRET and a Config with a 1m access TTL and a 1h
// refresh TTL, restoring an empty Config when the test ends.
func useJWTConfig(t *testing.T) {
	t.Helper()
	t.Setenv("JWT_SECRET", testSecret)
	Configure(Config{SecretEnv: "JWT_SECRET", AccessTTL: time.Minute, RefreshTTL: time.Hour})
	t.Cleanup(func() { Configure(Config{}) })
}
