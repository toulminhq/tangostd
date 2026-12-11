//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestValidateClaims — 두 발급자 꼴을 받고 sub·소문자 email·이름을 낸다, 이름이 없으면 local part, 100자로 자른다
package google

import (
	"strings"
	"testing"
)

func TestValidateClaims(t *testing.T) {
	t.Setenv("TANGOSTD_GOOGLE_TEST_CLIENT_ID", " "+testClientID+" ")
	for _, iss := range []string{"accounts.google.com", "https://accounts.google.com"} {
		info := validInfo()
		info["iss"] = iss
		got, err := validate(t, info)
		if err != nil || got["sub"] != "1234567890" || got["email"] != "person@gmail.com" || got["display-name"] != "홍길동" {
			t.Fatalf("iss %q: %v %v", iss, got, err)
		}
	}
	info := validInfo()
	info["name"] = "  "
	if got, err := validate(t, info); err != nil || got["display-name"] != "person" {
		t.Fatalf("fallback display name: %v %v", got, err)
	}
	info["name"] = strings.Repeat("가", 150)
	if got, err := validate(t, info); err != nil || len([]rune(got["display-name"].(string))) != 100 {
		t.Fatalf("truncate: %v", err)
	}
}
