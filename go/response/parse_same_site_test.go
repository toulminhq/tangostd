//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestParseSameSite — 빈 값·lax·strict·none(대소문자 무시), 그 밖은 오류
package response

import (
	"net/http"
	"testing"
)

func TestParseSameSite(t *testing.T) {
	for s, want := range map[string]http.SameSite{"": http.SameSiteLaxMode, "Lax": http.SameSiteLaxMode, "strict": http.SameSiteStrictMode, "NONE": http.SameSiteNoneMode} {
		if got, err := parseSameSite(s); got != want || err != nil {
			t.Errorf("%q: got %v %v", s, got, err)
		}
	}
	if _, err := parseSameSite("loose"); err == nil {
		t.Error("want error")
	}
}
