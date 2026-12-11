//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestCheckClaimsMessages — 거절마다 오류 문구를 고정하고, 여럿이 틀리면 aud·iss·exp·만료·email_verified·sub/email 순서로 앞의 것을 낸다
package google

import (
	"strconv"
	"testing"
	"time"
)

func TestCheckClaimsMessages(t *testing.T) {
	past := strconv.FormatInt(time.Now().Add(-time.Minute).Unix(), 10)
	cases := []struct {
		name   string
		mutate func(map[string]any)
		want   string
	}{
		{"audience", func(m map[string]any) { m["aud"] = "x" }, "google: audience mismatch"},
		{"issuer", func(m map[string]any) { m["iss"] = "x" }, "google: unexpected issuer"},
		{"invalid exp", func(m map[string]any) { m["exp"] = "x" }, "google: invalid exp"},
		{"expired", func(m map[string]any) { m["exp"] = past }, "google: token expired"},
		{"unverified", func(m map[string]any) { m["email-verified"] = "false" }, "google: email not verified"},
		{"identity", func(m map[string]any) { m["sub"] = "" }, "google: missing subject or email"},
		{"all wrong", func(m map[string]any) {
			m["aud"], m["iss"], m["exp"], m["email-verified"], m["sub"] = "x", "x", "x", "false", ""
		}, "google: audience mismatch"},
		{"iss and later", func(m map[string]any) { m["iss"], m["exp"], m["sub"] = "x", past, "" }, "google: unexpected issuer"},
		{"invalid exp and later", func(m map[string]any) { m["exp"], m["email-verified"] = "x", "false" }, "google: invalid exp"},
		{"expired and later", func(m map[string]any) { m["exp"], m["email"] = past, "bad" }, "google: token expired"},
		{"unverified and identity", func(m map[string]any) { m["email-verified"], m["email"] = "no", "bad" }, "google: email not verified"},
	}
	for _, c := range cases {
		info := validInfo()
		c.mutate(info)
		if _, err := checkClaims(info, testClientID); err == nil || err.Error() != c.want {
			t.Errorf("%s: got %v, want %q", c.name, err, c.want)
		}
	}
	if _, err := checkClaims(validInfo(), ""); err == nil || err.Error() != "google: client id is not configured" {
		t.Errorf("no client id: %v", err)
	}
	if _, err := checkClaims(nil, testClientID); err == nil || err.Error() != "google: audience mismatch" {
		t.Errorf("nil tokeninfo: %v", err)
	}
}
