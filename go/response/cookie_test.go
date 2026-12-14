//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestCookie — 쿠키가 쌓이고 응답 종류 do 뒤에도 남음, 입력 오류
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCookie(t *testing.T) {
	ctx := toulmin.NewContext()
	if err := NoContent(ctx, nil); err != nil {
		t.Fatal(err)
	}
	for _, n := range []string{"a", "b"} {
		if err := Cookie(ctx, toulmin.Backing{toulmin.InSpec{Name: "name", Value: n}}); err != nil {
			t.Fatal(err)
		}
	}
	got, _ := From(ctx)
	if got.Kind != KindNoContent || len(got.Cookies) != 2 || got.Cookies[1].Name != "b" {
		t.Fatalf("got %#v", got)
	}
	if err := Cookie(ctx, nil); err == nil {
		t.Fatal("want error")
	}
}
