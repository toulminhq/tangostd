//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestClearCookie — MaxAge -1 삭제 쿠키, 기본 Path=/, 지정 path·domain, 입력 오류
package response

import (
	"net/http"
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestClearCookie(t *testing.T) {
	ctx := toulmin.NewContext()
	if err := ClearCookie(ctx, toulmin.Backing{toulmin.InSpec{Name: "name", Value: "sid"}}); err != nil {
		t.Fatal(err)
	}
	if err := ClearCookie(ctx, toulmin.Backing{toulmin.InSpec{Name: "name", Value: "r"}, toulmin.InSpec{Name: "path", Value: "/auth"}, toulmin.InSpec{Name: "domain", Value: "ex.com"}}); err != nil {
		t.Fatal(err)
	}
	got, _ := From(ctx)
	want := []*http.Cookie{
		{Name: "sid", Path: "/", MaxAge: -1, Secure: true, HttpOnly: true, SameSite: http.SameSiteLaxMode},
		{Name: "r", Path: "/auth", Domain: "ex.com", MaxAge: -1, Secure: true, HttpOnly: true, SameSite: http.SameSiteLaxMode},
	}
	if !reflect.DeepEqual(got.Cookies, want) || got.Kind != "" {
		t.Fatalf("got %#v", got)
	}
	bad := []toulmin.Backing{nil, {toulmin.InSpec{Name: "name", Value: ""}}, {toulmin.InSpec{Name: "name", Value: "a"}, toulmin.InSpec{Name: "path", Value: 1}}}
	for i, s := range bad {
		if err := ClearCookie(ctx, s); err == nil {
			t.Errorf("bad %d: want error", i)
		}
	}
}
