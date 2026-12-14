//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotGreaterThan — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tango 보다 크지 않으면)
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsNotGreaterThan(t *testing.T) {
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
		{"holds int64", toulmin.Backing{toulmin.InSpec{Name: "value", Value: int64(701)}, toulmin.InSpec{Name: "target", Value: int64(700)}}, -1},
		{"fails int64", toulmin.Backing{toulmin.InSpec{Name: "value", Value: int64(699)}, toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"boundary equal int64", toulmin.Backing{toulmin.InSpec{Name: "value", Value: int64(700)}, toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"float vs int", toulmin.Backing{toulmin.InSpec{Name: "value", Value: float64(700.5)}, toulmin.InSpec{Name: "target", Value: int64(700)}}, -1},
		{"numeric string", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "701"}, toulmin.InSpec{Name: "target", Value: "700"}}, -1},
		{"missing value", toulmin.Backing{toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"absent ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"nope"}}, toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"missing target", toulmin.Backing{toulmin.InSpec{Name: "value", Value: int64(1)}}, 1},
		{"type mismatch: not a number", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "abc"}, toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"type mismatch: bool", toulmin.Backing{toulmin.InSpec{Name: "value", Value: true}, toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"score"}}, toulmin.InSpec{Name: "target", Value: int64(700)}}, 1},
		{"ctx ref", toulmin.Backing{toulmin.InSpec{Name: "value", Value: toulmin.CtxRef{Path: []string{"score"}}}, toulmin.InSpec{Name: "target", Value: "699"}}, -1},
	}
	for _, c := range cases {
		v, ev := IsNotGreaterThan(ctx, c.backing)
		if _, isFact := ev.(toulmin.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
