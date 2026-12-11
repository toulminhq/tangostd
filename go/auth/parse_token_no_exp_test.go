//ff:func feature=auth type=util control=sequence
//ff:what TestParseTokenRequiresExp — 같은 비밀로 서명했어도 exp 가 없는 토큰은 거절한다
package auth

import (
	"testing"

	"github.com/golang-jwt/jwt/v5"
)

func TestParseTokenRequiresExp(t *testing.T) {
	useJWTConfig(t)
	noExp, err := jwt.NewWithClaims(jwt.SigningMethodHS256, jwt.MapClaims{"user_id": 1}).SignedString([]byte(testSecret))
	if err != nil {
		t.Fatal(err)
	}
	if _, err := parseToken(noExp); err == nil {
		t.Fatal("expected error for a token without exp")
	}
}
