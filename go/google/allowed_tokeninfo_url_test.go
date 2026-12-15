//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestAllowedTokeninfoURL — https·루프백 http 주소는 부르고, 네트워크 http·다른 스킴 주소는 부르지 않고 unauthorized, 200 이 아닌 상태·큰 본문도 unauthorized
package google

import (
	"net/url"
	"strings"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestAllowedTokeninfoURL(t *testing.T) {
	cases := []struct {
		base string
		ok   bool
	}{
		{"https://oauth2.googleapis.com", true},
		{"https://mock.test:8443", true},
		{"http://127.0.0.1:18090", true},
		{"http://localhost:18090", true},
		{"http://[::1]:18090", true},
		{"http://mock.test:9", false},
		{"http://10.0.0.5", false},
		{"ftp://127.0.0.1", false},
	}
	for _, c := range cases {
		u, _ := url.Parse(c.base + "/tokeninfo")
		if got := allowedTokeninfoURL(u); got != c.ok {
			t.Errorf("allowedTokeninfoURL(%q) = %v", c.base, got)
		}
	}

	ctx := toulmin.NewContext()
	backing := toulmin.Backing{toulmin.InSpec{Name: "id-token", Value: "a.b.c"}, toulmin.InSpec{Name: "base-url-env", Value: "TANGOSTD_GOOGLE_TEST_BASE"}, toulmin.OutSpec{Name: "tokeninfo", Path: []string{"info"}}}
	seen := fakeGoogle(t, 200, `{"aud":"x"}`)
	t.Setenv("TANGOSTD_GOOGLE_TEST_BASE", "http://attacker.test")
	if err := FetchTokeninfo(ctx, backing); !rejected(err) || len(*seen) != 0 {
		t.Fatalf("network http base: %v, %d calls", err, len(*seen))
	}
	t.Setenv("TANGOSTD_GOOGLE_TEST_BASE", "http://127.0.0.1:9")
	if err := FetchTokeninfo(ctx, backing); err != nil || len(*seen) != 1 {
		t.Fatalf("loopback base: %v, %d calls", err, len(*seen))
	}
	fakeGoogle(t, 302, `{"aud":"x"}`)
	if err := FetchTokeninfo(ctx, backing); !rejected(err) {
		t.Fatalf("status 302: %v", err)
	}
	fakeGoogle(t, 200, `{"name":"`+strings.Repeat("a", maxBodyLen)+`"}`)
	if err := FetchTokeninfo(ctx, backing); !rejected(err) {
		t.Fatalf("oversized body: %v", err)
	}
}
