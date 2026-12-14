//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCountExceedsInvalid — 입력 누락, 잘못된 타입과 음수 상한은 오류 근거를 반환
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCountExceedsInvalid(t *testing.T) {
	ctx := toulmin.NewContext()
	value := toulmin.InSpec{Name: "value", Value: []int{42}}
	max := toulmin.InSpec{Name: "max", Value: int64(0)}
	for _, backing := range []toulmin.Backing{
		{max},
		{value},
		{value, toulmin.InSpec{Name: "max", Value: int64(-1)}},
		{value, toulmin.InSpec{Name: "max", Value: "1"}},
		{toulmin.InSpec{Name: "value", Value: "a string"}, max},
		{toulmin.InSpec{Name: "value", Value: nil}, max},
		{toulmin.InSpec{Name: "value", Path: []string{"missing"}}, max},
	} {
		got, evidence := CountExceeds(ctx, backing)
		if _, ok := evidence.(error); got != -1 || !ok {
			t.Errorf("%v: got (%v, %#v), want (-1, error)", backing, got, evidence)
		}
	}
}
