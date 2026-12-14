//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestFetchTokeninfo — 토큰을 넘기고 클레임을 map 으로 내며, 기본 주소·환경 변수 주소를 쓴다
package google

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFetchTokeninfo(t *testing.T) {
	seen := fakeGoogle(t, 200, `{"iss":"https://accounts.google.com","aud":"cid","sub":"42","email":"a@b.c","email_verified":"true","exp":"9999999999","name":"A"}`)
	ctx := toulmin.NewContext()
	out := toulmin.OutSpec{Name: "tokeninfo", Path: []string{"info"}}
	if err := FetchTokeninfo(ctx, toulmin.Backing{toulmin.InSpec{Name: "id-token", Value: "aaa.bbb-_.ccc"}, out}); err != nil {
		t.Fatal(err)
	}
	r := (*seen)[0]
	if r.Method != "GET" || r.URL.Host != "oauth2.googleapis.com" || r.URL.Path != "/tokeninfo" || r.URL.Query().Get("id_token") != "aaa.bbb-_.ccc" {
		t.Fatalf("request %s %s", r.Method, r.URL)
	}
	got, _ := ctx.Get("info")
	m := got.(map[string]any)
	want := map[string]string{"iss": "https://accounts.google.com", "aud": "cid", "sub": "42", "email": "a@b.c", "email-verified": "true", "exp": "9999999999", "name": "A"}
	for k, v := range want {
		if m[k] != v {
			t.Fatalf("%s = %v, want %s (%v)", k, m[k], v, m)
		}
	}
	t.Setenv("TANGOSTD_GOOGLE_TEST_BASE", " http://127.0.0.1:9/ ")
	base := toulmin.InSpec{Name: "base-url-env", Value: "TANGOSTD_GOOGLE_TEST_BASE"}
	if err := FetchTokeninfo(ctx, toulmin.Backing{toulmin.InSpec{Name: "id-token", Value: "a.b.c"}, base, out}); err != nil {
		t.Fatal(err)
	}
	if u := (*seen)[1].URL; u.Host != "127.0.0.1:9" || u.Path != "/tokeninfo" {
		t.Fatalf("override url %s", u)
	}
	t.Setenv("TANGOSTD_GOOGLE_TEST_BASE", "")
	if err := FetchTokeninfo(ctx, toulmin.Backing{toulmin.InSpec{Name: "id-token", Value: "a.b.c"}, base}); err != nil {
		t.Fatal(err)
	}
	if u := (*seen)[2].URL; u.Host != "oauth2.googleapis.com" {
		t.Fatalf("unset override must use the default, got %s", u)
	}
}
