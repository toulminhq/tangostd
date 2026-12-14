//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestHasDuplicatesInvalid — 중복 이후의 잘못된 값도 오류이며 잘못된 목록은 판정하지 않는다
package expression

import (
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"testing"
)

func TestHasDuplicatesInvalid(t *testing.T) {
	ctx := toulmin.NewContext()
	for _, backing := range []toulmin.Backing{
		nil,
		{toulmin.InSpec{Name: "list", Value: "foo,foo"}},
		{toulmin.InSpec{Name: "list", Value: []int{}}},
		{toulmin.InSpec{Name: "list", Value: []any{"x", "x", nil}}},
		{toulmin.InSpec{Name: "list", Value: []any{"1", int64(1)}}},
	} {
		v, ev := HasDuplicates(ctx, backing)
		if _, ok := ev.(error); v != -1 || !ok {
			t.Errorf("%v: got %v, %#v", backing, v, ev)
		}
	}
}
