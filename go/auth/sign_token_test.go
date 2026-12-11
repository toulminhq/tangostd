//ff:func feature=auth type=util control=sequence
//ff:what TestSignToken — claims+exp+jti 로 HS256 서명, 같은 claims 라도 토큰이 다름, 비밀·TTL·claims 오류는 각각 오류
package auth

import (
	"encoding/json"
	"strconv"
	"strings"
	"testing"
	"time"
)

func TestSignToken(t *testing.T) {
	useJWTConfig(t)
	cfg := currentConfig()
	before := time.Now()
	tok, exp, err := signToken(cfg, time.Minute, "AccessTTL", sampleClaim{UserID: 5})
	if err != nil || tok == "" {
		t.Fatalf("signToken: %q, %v", tok, err)
	}
	if exp.Before(before.Add(time.Minute)) || exp.After(time.Now().Add(time.Minute)) {
		t.Fatalf("exp %v not now+1m", exp)
	}
	claims, err := parseToken(tok)
	if err != nil || claims["user_id"] != json.Number("5") || claims["exp"] != json.Number(strconv.FormatInt(exp.Unix(), 10)) {
		t.Fatalf("parse back: %v, %v", claims, err)
	}
	if jti, _ := claims["jti"].(string); len(jti) != 32 {
		t.Fatalf("jti %v", claims["jti"])
	}
	if tok2, _, _ := signToken(cfg, time.Minute, "AccessTTL", sampleClaim{UserID: 5}); tok2 == tok {
		t.Fatal("same claims in the same second must still give different tokens")
	}

	if _, _, err := signToken(Config{}, time.Minute, "AccessTTL", nil); err == nil {
		t.Fatal("expected secret error")
	}
	if _, _, err := signToken(cfg, 0, "RefreshTTL", nil); err == nil || err.Error() != "auth: RefreshTTL not configured" {
		t.Fatalf("ttl: %v", err)
	}
	if _, _, err := signToken(cfg, time.Minute, "AccessTTL", "scalar"); err == nil || !strings.HasPrefix(err.Error(), "auth: marshal claims:") {
		t.Fatalf("claims: %v", err)
	}
}
