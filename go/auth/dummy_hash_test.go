//ff:func feature=auth type=util control=sequence
//ff:what TestDummyHash — DummyHash 는 비용이 DefaultCost 인 유효한 bcrypt 해시다 (없는 계정 경로도 같은 bcrypt 비용을 쓴다)
package auth

import (
	"testing"

	"golang.org/x/crypto/bcrypt"
)

func TestDummyHash(t *testing.T) {
	cost, err := bcrypt.Cost([]byte(DummyHash))
	if err != nil || cost != bcrypt.DefaultCost {
		t.Fatalf("DummyHash cost %d, %v", cost, err)
	}
}
