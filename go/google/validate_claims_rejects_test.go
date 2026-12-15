//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestValidateClaimsRejects — aud·iss·exp·email_verified·sub·email 이 틀리면 unauthorized, 클라이언트 ID 가 없으면 모두 거절, 입력 오류는 일반 오류
package google

import (
	"strconv"
	"strings"
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestValidateClaimsRejects(t *testing.T) {
	t.Setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", testClientID)
	cases := map[string]func(map[string]any){
		"wrong audience":       func(m map[string]any) { m["aud"] = "other.apps.googleusercontent.com" },
		"empty audience":       func(m map[string]any) { m["aud"] = "" },
		"wrong issuer":         func(m map[string]any) { m["iss"] = "https://evil.example" },
		"http issuer":          func(m map[string]any) { m["iss"] = "http://accounts.google.com" },
		"expired":              func(m map[string]any) { m["exp"] = strconv.FormatInt(time.Now().Add(-time.Minute).Unix(), 10) },
		"expires now":          func(m map[string]any) { m["exp"] = strconv.FormatInt(time.Now().Unix(), 10) },
		"non-numeric exp":      func(m map[string]any) { m["exp"] = "tomorrow" },
		"exp not a string":     func(m map[string]any) { m["exp"] = int64(9999999999) },
		"email not verified":   func(m map[string]any) { m["email-verified"] = "false" },
		"email verified case":  func(m map[string]any) { m["email-verified"] = "TRUE" },
		"missing sub":          func(m map[string]any) { m["sub"] = " " },
		"too long sub":         func(m map[string]any) { m["sub"] = strings.Repeat("1", 256) },
		"missing email":        func(m map[string]any) { delete(m, "email") },
		"email without at":     func(m map[string]any) { m["email"] = "person" },
		"email starts with at": func(m map[string]any) { m["email"] = "@gmail.com" },
		"email ends with at":   func(m map[string]any) { m["email"] = "person@" },
		"too long email":       func(m map[string]any) { m["email"] = strings.Repeat("a", 250) + "@x.com" },
	}
	for name, mutate := range cases {
		info := validInfo()
		mutate(info)
		if _, err := validate(t, info); !rejected(err) {
			t.Fatalf("%s: got %v, want unauthorized", name, err)
		}
	}
	t.Setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", "")
	info := validInfo()
	info["aud"] = ""
	if _, err := validate(t, info); !rejected(err) {
		t.Fatalf("unset client id must reject even an empty aud, got %v", err)
	}
	ctx := toulmin.NewContext()
	for _, backing := range []toulmin.Backing{
		{toulmin.InSpec{Name: "client-id-env", Value: "X"}},
		{toulmin.InSpec{Name: "tokeninfo", Value: validInfo()}},
		{toulmin.InSpec{Name: "tokeninfo", Value: "x"}, toulmin.InSpec{Name: "client-id-env", Value: "X"}},
	} {
		if err := ValidateClaims(ctx, backing); err == nil || rejected(err) {
			t.Fatalf("input error must be a plain error, got %v", err)
		}
	}
}
