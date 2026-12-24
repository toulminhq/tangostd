//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotGreaterThan — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tangdown 보다 크지 않으면)
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestIsNotGreaterThan(t *testing.T) {
	ctx := tangine.NewContext()
	ctx.Set("score", int64(700))
	ctx.Set("grade", "VIP")
	ctx.Set("flag", true)
	ctx.Set("blank", "")
	ctx.Set("grades", tangine.NewStringListSpec("grades", []string{"VIP"}))
	cases := []struct {
		name    string
		backing tangine.Backing
		want    float64
	}{
		{"holds int64", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(701)}, tangine.InSpec{Name: "target", Value: int64(700)}}, -1},
		{"fails int64", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(699)}, tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"boundary equal int64", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(700)}, tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"float vs int", tangine.Backing{tangine.InSpec{Name: "value", Value: float64(700.5)}, tangine.InSpec{Name: "target", Value: int64(700)}}, -1},
		{"numeric string", tangine.Backing{tangine.InSpec{Name: "value", Value: "701"}, tangine.InSpec{Name: "target", Value: "700"}}, -1},
		{"missing value", tangine.Backing{tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"absent ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"nope"}}, tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"missing target", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(1)}}, 1},
		{"type mismatch: not a number", tangine.Backing{tangine.InSpec{Name: "value", Value: "abc"}, tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"type mismatch: bool", tangine.Backing{tangine.InSpec{Name: "value", Value: true}, tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"score"}}, tangine.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"ctx ref", tangine.Backing{tangine.InSpec{Name: "value", Value: tangine.CtxRef{Path: []string{"score"}}}, tangine.InSpec{Name: "target", Value: "699"}}, -1},
	}
	for _, c := range cases {
		v, ev := IsNotGreaterThan(ctx, c.backing)
		if _, isFact := ev.(tangine.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
