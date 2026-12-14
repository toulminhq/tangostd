//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestHeader — 헤더가 쌓이고(Add) 앞 Value 는 바뀌지 않음, 응답 종류 뒤에도 남음, 입력 오류
package response

import (
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHeader(t *testing.T) {
	ctx := toulmin.NewContext()
	h := func(n, v string) toulmin.Backing {
		return toulmin.Backing{toulmin.InSpec{Name: "name", Value: n}, toulmin.InSpec{Name: "value", Value: v}}
	}
	if err := Header(ctx, h("x-a", "1")); err != nil {
		t.Fatal(err)
	}
	before, _ := From(ctx)
	if err := Redirect(ctx, toulmin.Backing{toulmin.InSpec{Name: "location", Value: "/"}}); err != nil {
		t.Fatal(err)
	}
	if err := Header(ctx, h("X-A", "2")); err != nil {
		t.Fatal(err)
	}
	got, _ := From(ctx)
	if got.Kind != KindRedirect || !reflect.DeepEqual(got.Headers["X-A"], []string{"1", "2"}) || len(before.Headers["X-A"]) != 1 {
		t.Fatalf("got %#v, before %#v", got, before)
	}
	bad := []toulmin.Backing{nil, h("", "v"), {toulmin.InSpec{Name: "name", Value: "n"}}}
	for i, s := range bad {
		if err := Header(ctx, s); err == nil {
			t.Errorf("bad %d: want error", i)
		}
	}
}
