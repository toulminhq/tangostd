//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotIn — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tango 중 하나가 아니면)
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsNotIn(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("score", int64(700))
	ctx.Set("grade", "VIP")
	ctx.Set("flag", true)
	ctx.Set("blank", "")
	ctx.Set("grades", toulmin.NewStringListSpec("grades", []string{"VIP"}))
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
	}{
		{"holds: comma list", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "GOLD"}, toulmin.InSpec{Name: "list", Value: "VIP, GOLD"}}, -1},
		{"fails: comma list", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "SILVER"}, toulmin.InSpec{Name: "list", Value: "VIP, GOLD"}}, 1},
		{"boundary: comma list trims spaces", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "GOLD"}, toulmin.InSpec{Name: "list", Value: " VIP ,  GOLD "}}, -1},
		{"holds: list spec exact", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "a,b"}, toulmin.InSpec{Name: "list", Value: toulmin.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, -1},
		{"boundary: list spec does not split", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "a"}, toulmin.InSpec{Name: "list", Value: toulmin.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, 1},
		{"boundary: list spec does not trim", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "GOLD"}, toulmin.InSpec{Name: "list", Value: toulmin.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, 1},
		{"boundary: list spec case sensitive", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "vip"}, toulmin.InSpec{Name: "list", Value: toulmin.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, 1},
		{"missing value", toulmin.Backing{toulmin.InSpec{Name: "list", Value: "VIP"}}, 1},
		{"absent ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"nope"}}, toulmin.InSpec{Name: "list", Value: "VIP"}}, 1},
		{"missing list", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "VIP"}}, 1},
		{"type mismatch: int64 in string list", toulmin.Backing{toulmin.InSpec{Name: "value", Value: int64(2)}, toulmin.InSpec{Name: "list", Value: "1, 2, 3"}}, -1},
		{"ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"grade"}}, toulmin.InSpec{Name: "list", Value: toulmin.NewStringListSpec("grades", []string{"VIP", "a,b", " GOLD"})}}, -1},
		{"ctx ref list", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "VIP"}, toulmin.InSpec{Name: "list", Value: toulmin.CtxRef{Path: []string{"grades"}}}}, -1},
	}
	for _, c := range cases {
		v, ev := IsNotIn(ctx, c.backing)
		if _, isFact := ev.(toulmin.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
