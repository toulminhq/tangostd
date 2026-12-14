//ff:func feature=response type=util control=sequence
//ff:what TestJSON — 모든 입력을 본문으로 KindJSON·상태 0 응답, 출력은 무시, 없는 맥락은 nil, 헤더·쿠키 유지
package response

import (
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestJSON(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("user", map[string]any{"id": int64(7), "email": "a@b.c"})
	if err := Header(ctx, toulmin.Backing{toulmin.InSpec{Name: "name", Value: "X-A"}, toulmin.InSpec{Name: "value", Value: "1"}}); err != nil {
		t.Fatal(err)
	}
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "user", Path: []string{"user"}},
		toulmin.InSpec{Name: "id", Path: []string{"user", "id"}},
		toulmin.InSpec{Name: "access_token", Value: "tok"},
		toulmin.InSpec{Name: "total", Value: int64(3)},
		toulmin.InSpec{Name: "missing", Path: []string{"nope"}},
		toulmin.OutSpec{Name: "x", Path: []string{"x"}},
	}
	if err := JSON(ctx, backing); err != nil {
		t.Fatal(err)
	}
	got, _ := From(ctx)
	want := map[string]any{
		"user":         map[string]any{"id": int64(7), "email": "a@b.c"},
		"id":           int64(7),
		"access_token": "tok",
		"total":        int64(3),
		"missing":      nil,
	}
	if got.Kind != KindJSON || got.Status != 0 || !reflect.DeepEqual(got.Body, want) || got.Headers.Get("X-A") != "1" {
		t.Fatalf("got %#v", got)
	}
	if _, ok := ctx.Get("x"); ok {
		t.Fatal("outputs must be ignored")
	}
	if err := JSON(ctx, nil); err != nil {
		t.Fatal(err)
	}
	if got, _ := From(ctx); !reflect.DeepEqual(got.Body, map[string]any{}) {
		t.Fatalf("empty: got %#v", got)
	}
}
