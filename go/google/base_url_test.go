//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestBaseURL — 변수 이름이 없거나 값이 비면 기본 주소, 있으면 다듬고 끝의 /를 뗀 값
package google

import "testing"

// TestBaseURL covers every branch of baseURL.
func TestBaseURL(t *testing.T) {
	const env = "TANGOSTD_GOOGLE_TEST_BASE_URL"
	cases := []struct {
		name    string
		envName string
		value   string
		want    string
	}{
		{"no variable name", "", "", defaultBaseURL},
		{"unset or blank", env, "  ", defaultBaseURL},
		{"trimmed", env, " http://127.0.0.1:8080// ", "http://127.0.0.1:8080"},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			t.Setenv(env, c.value)
			if got := baseURL(c.envName); got != c.want {
				t.Errorf("baseURL(%q) = %q, want %q", c.envName, got, c.want)
			}
		})
	}
}
