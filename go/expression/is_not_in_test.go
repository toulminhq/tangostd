//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotIn — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tangdown 중 하나가 아니면)
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestIsNotIn(t *testing.T) {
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
		{"holds: comma list", tangine.Backing{tangine.InSpec{Name: "value", Value: "GOLD"}, tangine.InSpec{Name: "list", Value: "VIP, GOLD"}}, -1},
		{"fails: comma list", tangine.Backing{tangine.InSpec{Name: "value", Value: "SILVER"}, tangine.InSpec{Name: "list", Value: "VIP, GOLD"}}, 1},
		{"boundary: comma list trims spaces", tangine.Backing{tangine.InSpec{Name: "value", Value: "GOLD"}, tangine.InSpec{Name: "list", Value: " VIP ,  GOLD "}}, -1},
		{"holds: list spec exact", tangine.Backing{tangine.InSpec{Name: "value", Value: "a,b"}, tangine.InSpec{Name: "list", Value: tangine.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, -1},
		{"boundary: list spec does not split", tangine.Backing{tangine.InSpec{Name: "value", Value: "a"}, tangine.InSpec{Name: "list", Value: tangine.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, 1},
		{"boundary: list spec does not trim", tangine.Backing{tangine.InSpec{Name: "value", Value: "GOLD"}, tangine.InSpec{Name: "list", Value: tangine.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, 1},
		{"boundary: list spec case sensitive", tangine.Backing{tangine.InSpec{Name: "value", Value: "vip"}, tangine.InSpec{Name: "list", Value: tangine.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, 1},
		{"missing value", tangine.Backing{tangine.InSpec{Name: "list", Value: "VIP"}}, 1},
		{"absent ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"nope"}}, tangine.InSpec{Name: "list", Value: "VIP"}}, 1},
		{"missing list", tangine.Backing{tangine.InSpec{Name: "value", Value: "VIP"}}, 1},
		{"type mismatch: int64 in string list", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(2)}, tangine.InSpec{Name: "list", Value: "1, 2, 3"}}, -1},
		{"ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"grade"}}, tangine.InSpec{Name: "list", Value: tangine.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, -1},
		{"ctx ref list", tangine.Backing{tangine.InSpec{Name: "value", Value: "VIP"}, tangine.InSpec{Name: "list", Value: tangine.CtxRef{Path: []string{"grades"}}}}, -1},
	}
	for _, c := range cases {
		v, ev := IsNotIn(ctx, c.backing)
		if _, isFact := ev.(tangine.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
