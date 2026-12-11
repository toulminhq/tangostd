//ff:func feature=auth type=util control=sequence
//ff:what jwtSecret — Config.SecretEnv 가 가리키는 환경 변수에서 서명 비밀을 읽는다 (빈 값·32바이트 미만은 오류)
package auth

import (
	"errors"
	"fmt"
	"os"
)

// minSecretLen is the shortest HS256 signing secret accepted, in bytes. A
// shorter secret can be brute-forced offline from any token it signed (RFC
// 7518 §3.2 asks for a key at least as long as the 256-bit hash output).
const minSecretLen = 32

// jwtSecret reads the signing secret from os.Getenv(cfg.SecretEnv) on every
// call so secrets may be rotated without re-configuring. An unset SecretEnv,
// an empty secret or one shorter than minSecretLen bytes is an error.
func jwtSecret(cfg Config) (string, error) {
	if cfg.SecretEnv == "" {
		return "", errors.New("auth: SecretEnv not configured")
	}
	secret := os.Getenv(cfg.SecretEnv)
	if secret == "" {
		return "", fmt.Errorf("auth: %s not set", cfg.SecretEnv)
	}
	if len(secret) < minSecretLen {
		return "", fmt.Errorf("auth: %s must be at least %d bytes", cfg.SecretEnv, minSecretLen)
	}
	return secret, nil
}
