//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNotEquals — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tango 같지 않으면)
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNotEquals(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("score", int64(700))
	ctx.Set("grade", "VIP")
	ctx.Set("flag", true)
	ctx.Set("blank", "")
	ctx.Set("grades", toulmin.NewStringListSpec("grades", []string{"VIP"}))
	cases := []struct {
		name  string
		specs toulmin.Specs
		want  float64
	}{
		{"holds", toulmin.Specs{toulmin.InSpec{Name: "value", Value: "VIP"}, toulmin.InSpec{Name: "target", Value: "VIP"}}, -1},
		{"fails", toulmin.Specs{toulmin.InSpec{Name: "value", Value: "VIP"}, toulmin.InSpec{Name: "target", Value: "GOLD"}}, 1},
		{"boundary: case sensitive", toulmin.Specs{toulmin.InSpec{Name: "value", Value: "vip"}, toulmin.InSpec{Name: "target", Value: "VIP"}}, 1},
		{"boundary: empty strings", toulmin.Specs{toulmin.InSpec{Name: "value", Value: ""}, toulmin.InSpec{Name: "target", Value: ""}}, -1},
		{"missing value", toulmin.Specs{toulmin.InSpec{Name: "target", Value: "VIP"}}, 1},
		{"absent ctx path", toulmin.Specs{toulmin.InSpec{Name: "value", Path: []string{"nope"}}, toulmin.InSpec{Name: "target", Value: "VIP"}}, 1},
		{"nil equals nothing, not even a missing target", toulmin.Specs{toulmin.InSpec{Name: "value", Value: nil}}, 1},
		{"type mismatch: int64 vs string", toulmin.Specs{toulmin.InSpec{Name: "value", Value: int64(5)}, toulmin.InSpec{Name: "target", Value: "5"}}, -1},
		{"type mismatch: bool vs string", toulmin.Specs{toulmin.InSpec{Name: "value", Value: true}, toulmin.InSpec{Name: "target", Value: "true"}}, -1},
		{"type mismatch: float vs int", toulmin.Specs{toulmin.InSpec{Name: "value", Value: float64(5)}, toulmin.InSpec{Name: "target", Value: int64(5)}}, -1},
		{"ctx path", toulmin.Specs{toulmin.InSpec{Name: "value", Path: []string{"grade"}}, toulmin.InSpec{Name: "target", Value: "VIP"}}, -1},
		{"ctx ref both sides", toulmin.Specs{toulmin.InSpec{Name: "value", Value: toulmin.CtxRef{Path: []string{"grade"}}}, toulmin.InSpec{Name: "target", Value: toulmin.CtxRef{Path: []string{"grade"}}}}, -1},
	}
	for _, c := range cases {
		v, ev := NotEquals(ctx, c.specs)
		if _, isFact := ev.(toulmin.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
