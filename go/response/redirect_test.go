//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestRedirect — 기본 302, 지정 303, location 누락·빈 값·잘못된 상태·타입 오류
package response

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestRedirect(t *testing.T) {
	ctx := toulmin.NewContext()
	loc := toulmin.InSpec{Name: "location", Value: "/home"}
	if err := Redirect(ctx, toulmin.Backing{loc}); err != nil {
		t.Fatal(err)
	}
	if got, _ := From(ctx); got.Kind != KindRedirect || got.Status != 302 || got.Location != "/home" {
		t.Fatalf("got %#v", got)
	}
	if err := Redirect(ctx, toulmin.Backing{loc, toulmin.InSpec{Name: "status", Value: int64(303)}}); err != nil {
		t.Fatal(err)
	}
	if got, _ := From(ctx); got.Status != 303 {
		t.Fatalf("got %#v", got)
	}
	bad := []toulmin.Backing{
		nil,
		{toulmin.InSpec{Name: "location", Value: ""}},
		{loc, toulmin.InSpec{Name: "status", Value: "x"}},
		{loc, toulmin.InSpec{Name: "status", Value: int64(200)}},
	}
	for i, s := range bad {
		if err := Redirect(ctx, s); err == nil {
			t.Errorf("bad %d: want error", i)
		}
	}
}
