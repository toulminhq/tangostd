//ff:func feature=google type=util control=sequence
//ff:what baseURL — envName 이 가리키는 환경 변수의 tokeninfo 주소(끝 / 제거), 비었으면 Google 기본 주소
package google

import (
	"os"
	"strings"
)

// baseURL reads the tokeninfo base address from os.Getenv(envName) (trimmed,
// trailing slashes removed), falling back to defaultBaseURL when envName is
// empty or the variable is unset. Only the address changes; the claims are
// still validated by ValidateClaims.
func baseURL(envName string) string {
	if envName == "" {
		return defaultBaseURL
	}
	base := strings.TrimRight(strings.TrimSpace(os.Getenv(envName)), "/")
	if base == "" {
		return defaultBaseURL
	}
	return base
}
