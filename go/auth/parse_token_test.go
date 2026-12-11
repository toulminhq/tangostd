//ff:func feature=auth type=util control=iteration dimension=1
//ff:what TestParseToken — 유효한 HS256 은 claims, 비밀 없음·쓰레기·alg=none·다른 비밀·만료는 오류
package auth

import (
	"testing"
	"time"

	"github.com/golang-jwt/jwt/v5"
)

func TestParseToken(t *testing.T) {
	useJWTConfig(t)
	tok, _, err := signToken(currentConfig(), time.Minute, "AccessTTL", sampleClaim{Role: "admin"})
	if err != nil {
		t.Fatal(err)
	}
	claims, err := parseToken(tok)
	if err != nil || claims["role"] != "admin" {
		t.Fatalf("valid: %v, %v", claims, err)
	}

	bad := []string{
		"garbage.not.jwt",
		// alg=none, payload {"user_id":1}, empty signature.
		"eyJhbGciOiJub25lIiwidHlwIjoiSldUIn0.eyJ1c2VyX2lkIjoxfQ.",
	}
	other, _ := jwt.NewWithClaims(jwt.SigningMethodHS256, jwt.MapClaims{"a": 1}).SignedString([]byte("other-secret"))
	expired, _ := jwt.NewWithClaims(jwt.SigningMethodHS256, jwt.MapClaims{"exp": time.Now().Add(-time.Minute).Unix()}).SignedString([]byte(testSecret))
	hs512, _ := jwt.NewWithClaims(jwt.SigningMethodHS512, jwt.MapClaims{"a": 1}).SignedString([]byte(testSecret))
	bad = append(bad, other, expired, hs512)
	for _, b := range bad {
		if _, err := parseToken(b); err == nil {
			t.Errorf("expected error for %q", b)
		}
	}

	Configure(Config{})
	if _, err := parseToken(tok); err == nil {
		t.Fatal("expected error without SecretEnv")
	}
}
