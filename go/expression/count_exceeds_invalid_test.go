//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCountExceedsInvalid — 입력 누락, 잘못된 타입과 음수 상한은 오류 근거를 반환
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestCountExceedsInvalid(t *testing.T) {
	ctx := tangine.NewContext()
	value := tangine.InSpec{Name: "value", Value: []int{42}}
	max := tangine.InSpec{Name: "max", Value: int64(0)}
	for _, backing := range []tangine.Backing{
		{max},
		{value},
		{value, tangine.InSpec{Name: "max", Value: int64(-1)}},
		{value, tangine.InSpec{Name: "max", Value: "1"}},
		{tangine.InSpec{Name: "value", Value: "a string"}, max},
		{tangine.InSpec{Name: "value", Value: nil}, max},
		{tangine.InSpec{Name: "value", Path: []string{"missing"}}, max},
	} {
		got, evidence := CountExceeds(ctx, backing)
		if _, ok := evidence.(error); got != -1 || !ok {
			t.Errorf("%v: got (%v, %#v), want (-1, error)", backing, got, evidence)
		}
	}
}
