//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestReadCookie — 기본값(Path=/·Secure·HttpOnly·Lax), 지정 값, 각 입력 오류, none+insecure 거절
package response

import (
	"net/http"
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestReadCookie(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(n string, v any) toulmin.InSpec { return toulmin.InSpec{Name: n, Value: v} }
	got, err := readCookie(ctx, toulmin.Backing{in("name", "sid"), in("value", "v")})
	want := &http.Cookie{Name: "sid", Value: "v", Path: "/", Secure: true, HttpOnly: true, SameSite: http.SameSiteLaxMode}
	if err != nil || !reflect.DeepEqual(got, want) {
		t.Fatalf("defaults: got %#v %v", got, err)
	}
	got, err = readCookie(ctx, toulmin.Backing{in("name", "c"), in("path", "/api"), in("domain", "ex.com"), in("max-age", int64(60)),
		in("secure", true), in("http-only", false), in("same-site", "none")})
	want = &http.Cookie{Name: "c", Path: "/api", Domain: "ex.com", MaxAge: 60, Secure: true, SameSite: http.SameSiteNoneMode}
	if err != nil || !reflect.DeepEqual(got, want) {
		t.Fatalf("set: got %#v %v", got, err)
	}
	name := in("name", "c")
	bad := []toulmin.Backing{
		nil,
		{in("name", "")},
		{name, in("value", 1)},
		{name, in("max-age", "1")},
		{name, in("secure", "yes")},
		{name, in("http-only", "yes")},
		{name, in("same-site", "x")},
		{name, in("same-site", "none"), in("secure", false)},
	}
	for i, s := range bad {
		if _, err := readCookie(ctx, s); err == nil {
			t.Errorf("bad %d: want error", i)
		}
	}
}
