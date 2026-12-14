//ff:func feature=response type=util control=iteration dimension=1
//ff:what TestJSONStatus — 상태와 본문, 본문 없음은 빈 객체, 상태 누락·범위 밖·본문 타입 오류
package response

import (
	"reflect"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestJSONStatus(t *testing.T) {
	ctx := toulmin.NewContext()
	body := map[string]any{"job": "j1"}
	if err := JSONStatus(ctx, toulmin.Backing{toulmin.InSpec{Name: "status", Value: int64(202)}, toulmin.InSpec{Name: "body", Value: body}}); err != nil {
		t.Fatal(err)
	}
	if got, _ := From(ctx); got.Kind != KindJSON || got.Status != 202 || !reflect.DeepEqual(got.Body, body) {
		t.Fatalf("got %#v", got)
	}
	if err := JSONStatus(ctx, toulmin.Backing{toulmin.InSpec{Name: "status", Value: int64(201)}}); err != nil {
		t.Fatal(err)
	}
	if got, _ := From(ctx); got.Status != 201 || got.Body == nil || len(got.Body) != 0 {
		t.Fatalf("no body: got %#v", got)
	}
	bad := []toulmin.Backing{
		nil,
		{toulmin.InSpec{Name: "status", Value: int64(99)}},
		{toulmin.InSpec{Name: "status", Value: int64(600)}},
		{toulmin.InSpec{Name: "status", Value: int64(200)}, toulmin.InSpec{Name: "body", Value: "x"}},
	}
	for i, s := range bad {
		if err := JSONStatus(ctx, s); err == nil {
			t.Errorf("bad %d: want error", i)
		}
	}
}
