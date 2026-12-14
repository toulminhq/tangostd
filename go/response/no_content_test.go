//ff:func feature=response type=util control=sequence
//ff:what TestNoContent — 204, 앞 본문을 지우고 쿠키는 유지
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNoContent(t *testing.T) {
	ctx := toulmin.NewContext()
	if err := Cookie(ctx, toulmin.Backing{toulmin.InSpec{Name: "name", Value: "a"}}); err != nil {
		t.Fatal(err)
	}
	if err := JSON(ctx, toulmin.Backing{toulmin.InSpec{Name: "x", Value: "1"}}); err != nil {
		t.Fatal(err)
	}
	if err := NoContent(ctx, nil); err != nil {
		t.Fatal(err)
	}
	got, _ := From(ctx)
	if got.Kind != KindNoContent || got.Status != 204 || got.Body != nil || len(got.Cookies) != 1 {
		t.Fatalf("got %#v", got)
	}
}
