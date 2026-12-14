//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestHasKeyInvalid — 누락된 입력과 자료형 불일치를 오류로 처리한다
package expression

import (
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"testing"
)

func TestHasKeyInvalid(t *testing.T) {
	ctx := toulmin.NewContext()
	key := toulmin.InSpec{Name: "key", Value: "x"}
	value := toulmin.InSpec{Name: "value", Value: map[string]int{"x": 1}}
	for _, backing := range []toulmin.Backing{
		{key},
		{value},
		{value, toulmin.InSpec{Name: "key", Value: 123}},
		{key, toulmin.InSpec{Name: "value", Value: map[int]int{}}},
		{key, toulmin.InSpec{Name: "value", Value: []string{"x"}}},
	} {
		v, ev := HasKey(ctx, backing)
		if _, ok := ev.(error); v != -1 || !ok {
			t.Errorf("%v: got %v, %#v", backing, v, ev)
		}
	}
}
