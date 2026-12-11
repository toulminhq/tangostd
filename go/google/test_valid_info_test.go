//ff:func feature=google type=util control=sequence
//ff:what validInfo — 시험 도우미: 검사를 통과하는 tokeninfo map
package google

import (
	"strconv"
	"time"
)

const testClientID = "test-client.apps.googleusercontent.com"

func validInfo() map[string]any {
	return map[string]any{
		"iss":            "https://accounts.google.com",
		"aud":            testClientID,
		"sub":            "1234567890",
		"email":          "Person@Gmail.com",
		"email-verified": "true",
		"exp":            strconv.FormatInt(time.Now().Add(time.Hour).Unix(), 10),
		"name":           "홍길동",
	}
}
