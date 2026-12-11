//ff:func feature=auth type=util control=sequence
//ff:what TestSignTokenTyp — 리프레시 토큰에만 typ=refresh 가 붙는다
package auth

import (
	"testing"
	"time"
)

func TestSignTokenTyp(t *testing.T) {
	useJWTConfig(t)
	cfg := currentConfig()
	access, _, _ := signToken(cfg, time.Minute, "AccessTTL", nil)
	refresh, _, _ := signToken(cfg, time.Hour, "RefreshTTL", nil)
	ac, err := parseToken(access)
	if err != nil {
		t.Fatal(err)
	}
	if _, ok := ac["typ"]; ok {
		t.Fatalf("access token has typ: %v", ac)
	}
	rc, err := parseToken(refresh)
	if err != nil || rc["typ"] != refreshTyp {
		t.Fatalf("refresh token typ: %v, %v", rc, err)
	}
}
