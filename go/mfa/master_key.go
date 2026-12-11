//ff:func feature=mfa type=util control=sequence
//ff:what masterKey — keyEnv 가 가리키는 환경 변수에서 32바이트 hex 마스터 키를 매번 읽는다 (없거나 틀리면 오류)
package mfa

import (
	"encoding/hex"
	"fmt"
	"os"
	"strings"
)

// masterKey reads os.Getenv(keyEnv) on every call (a rotated key takes effect
// on restart without re-configuring) and decodes it as 64 hex characters. A
// missing or malformed key is an error, so callers fail closed.
func masterKey(keyEnv string) ([]byte, error) {
	k, err := hex.DecodeString(strings.TrimSpace(os.Getenv(keyEnv)))
	if err != nil || len(k) != 32 {
		return nil, fmt.Errorf("mfa: %s must be 64 hex characters (32 bytes)", keyEnv)
	}
	return k, nil
}
