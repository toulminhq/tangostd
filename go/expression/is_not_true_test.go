//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotTrue — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tangdown `x` 이 아니고)
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestIsNotTrue(t *testing.T) {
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
		{"holds: bool", tangine.Backing{tangine.InSpec{Name: "value", Value: true}}, -1},
		{"fails: bool", tangine.Backing{tangine.InSpec{Name: "value", Value: false}}, 1},
		{"holds: string true", tangine.Backing{tangine.InSpec{Name: "value", Value: "true"}}, -1},
		{"boundary: case sensitive", tangine.Backing{tangine.InSpec{Name: "value", Value: "True"}}, 1},
		{"missing value", tangine.Backing{}, 1},
		{"absent ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"nope"}}}, 1},
		{"type mismatch: int64 1", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(1)}}, 1},
		{"ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"flag"}}}, -1},
		{"ctx ref", tangine.Backing{tangine.InSpec{Name: "value", Value: tangine.CtxRef{Path: []string{"flag"}}}}, -1},
		{"absent ctx ref", tangine.Backing{tangine.InSpec{Name: "value", Value: tangine.CtxRef{Path: []string{"nope"}}}}, 1},
	}
	for _, c := range cases {
		v, ev := IsNotTrue(ctx, c.backing)
		if _, isFact := ev.(tangine.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
