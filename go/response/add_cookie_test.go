//ff:func feature=response type=util control=sequence
//ff:what TestAddCookie — 쿠키를 덧붙이고 앞서 읽은 Value 의 슬라이스는 바꾸지 않음
package response

import (
	"net/http"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestAddCookie(t *testing.T) {
	ctx := toulmin.NewContext()
	addCookie(ctx, &http.Cookie{Name: "a"})
	before, _ := From(ctx)
	addCookie(ctx, &http.Cookie{Name: "b"})
	got, _ := From(ctx)
	if len(before.Cookies) != 1 || len(got.Cookies) != 2 || got.Cookies[1].Name != "b" {
		t.Fatalf("got %#v, before %#v", got, before)
	}
}
