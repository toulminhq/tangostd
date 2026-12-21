//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCountExceedsGraph — 같은 함수를 서로 다른 입력의 주장·반박·예외로 등록해 평가
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestCountExceedsGraph(t *testing.T) {
	g := tangine.NewGraph("limit")
	anyItem := tangine.InSpec{Name: "max", Value: int64(0)}
	over := g.Rule(CountExceeds).With(tangine.InSpec{Name: "value", Path: []string{"files"}}).
		With(tangine.InSpec{Name: "max", Value: int64(1)})
	waived := g.Counter(CountExceeds).With(tangine.InSpec{Name: "value", Path: []string{"waivers"}}).With(anyItem)
	invalid := g.Except(CountExceeds).With(tangine.InSpec{Name: "value", Path: []string{"errors"}}).With(anyItem)
	waived.Attacks(over)
	invalid.Attacks(over)

	ctx := tangine.NewContext()
	ctx.Set("files", []string{"a", "b"})
	for _, tc := range []struct {
		waivers, errors []string
		want            float64
	}{
		{nil, nil, 1},
		{[]string{"approved"}, nil, 0},
		{nil, []string{"invalid input"}, -1},
	} {
		ctx.Set("waivers", tc.waivers)
		ctx.Set("errors", tc.errors)
		results, _, err := g.Evaluate(ctx)
		if err != nil || results != tc.want {
			t.Errorf("%v: got %v, %v", tc, results, err)
		}
	}
}
