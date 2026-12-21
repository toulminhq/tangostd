//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNotEquals — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tangdown 같지 않으면)
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestNotEquals(t *testing.T) {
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
		{"holds", tangine.Backing{tangine.InSpec{Name: "value", Value: "VIP"}, tangine.InSpec{Name: "target", Value: "VIP"}}, -1},
		{"fails", tangine.Backing{tangine.InSpec{Name: "value", Value: "VIP"}, tangine.InSpec{Name: "target", Value: "GOLD"}}, 1},
		{"boundary: case sensitive", tangine.Backing{tangine.InSpec{Name: "value", Value: "vip"}, tangine.InSpec{Name: "target", Value: "VIP"}}, 1},
		{"boundary: empty strings", tangine.Backing{tangine.InSpec{Name: "value", Value: ""}, tangine.InSpec{Name: "target", Value: ""}}, -1},
		{"missing value", tangine.Backing{tangine.InSpec{Name: "target", Value: "VIP"}}, 1},
		{"absent ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"nope"}}, tangine.InSpec{Name: "target", Value: "VIP"}}, 1},
		{"nil equals nothing, not even a missing target", tangine.Backing{tangine.InSpec{Name: "value", Value: nil}}, 1},
		{"type mismatch: int64 vs string", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(5)}, tangine.InSpec{Name: "target", Value: "5"}}, -1},
		{"type mismatch: bool vs string", tangine.Backing{tangine.InSpec{Name: "value", Value: true}, tangine.InSpec{Name: "target", Value: "true"}}, -1},
		{"type mismatch: float vs int", tangine.Backing{tangine.InSpec{Name: "value", Value: float64(5)}, tangine.InSpec{Name: "target", Value: int64(5)}}, -1},
		{"ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"grade"}}, tangine.InSpec{Name: "target", Value: "VIP"}}, -1},
		{"ctx ref both sides", tangine.Backing{tangine.InSpec{Name: "value", Value: tangine.CtxRef{Path: []string{"grade"}}}, tangine.InSpec{Name: "target", Value: tangine.CtxRef{Path: []string{"grade"}}}}, -1},
	}
	for _, c := range cases {
		v, ev := NotEquals(ctx, c.backing)
		if _, isFact := ev.(tangine.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
