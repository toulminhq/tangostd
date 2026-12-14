//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestCountExceedsGraph — 같은 함수를 서로 다른 입력의 주장·반박·예외로 등록해 평가
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestCountExceedsGraph(t *testing.T) {
	g := toulmin.NewGraph("limit")
	anyItem := toulmin.InSpec{Name: "max", Value: int64(0)}
	over := g.Rule(CountExceeds).With(toulmin.InSpec{Name: "value", Path: []string{"files"}}).
		With(toulmin.InSpec{Name: "max", Value: int64(1)})
	waived := g.Counter(CountExceeds).With(toulmin.InSpec{Name: "value", Path: []string{"waivers"}}).With(anyItem)
	invalid := g.Except(CountExceeds).With(toulmin.InSpec{Name: "value", Path: []string{"errors"}}).With(anyItem)
	waived.Attacks(over)
	invalid.Attacks(over)

	ctx := toulmin.NewContext()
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
		results, err := g.Evaluate(ctx)
		if err != nil || len(results) != 1 || results[0].Verdict != tc.want {
			t.Errorf("%v: got %v, %v", tc, results, err)
		}
	}
}
