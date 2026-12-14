//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCountExceeds — 컬렉션 종류별 경계값과 실제 개수 근거를 확인
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCountExceeds(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("cap", int64(1))
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "value", Path: []string{"items"}},
		toulmin.InSpec{Name: "max", Path: []string{"cap"}},
	}
	cases := []struct {
		items any
		count int64
		want  float64
	}{
		{[]string(nil), 0, -1},
		{map[int]bool(nil), 0, -1},
		{[1]string{"first"}, 1, -1},
		{map[string]bool{"a": true, "b": false}, 2, 1},
		{[]int{1, 1, 1}, 3, 1},
	}
	for _, tc := range cases {
		ctx.Set("items", tc.items)
		got, evidence := CountExceeds(ctx, backing)
		want := toulmin.Fact{Where: "value", Expected: "count exceeds 1", Actual: tc.count}
		if got != tc.want || evidence != want {
			t.Errorf("%T: got (%v, %#v), want (%v, %#v)", tc.items, got, evidence, tc.want, want)
		}
	}
}
