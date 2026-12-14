//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotTrue — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tango `x` 이 아니고)
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsNotTrue(t *testing.T) {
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
		{"holds: bool", toulmin.Backing{toulmin.InSpec{Name: "value", Value: true}}, -1},
		{"fails: bool", toulmin.Backing{toulmin.InSpec{Name: "value", Value: false}}, 1},
		{"holds: string true", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "true"}}, -1},
		{"boundary: case sensitive", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "True"}}, 1},
		{"missing value", toulmin.Backing{}, 1},
		{"absent ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"nope"}}}, 1},
		{"type mismatch: int64 1", toulmin.Backing{toulmin.InSpec{Name: "value", Value: int64(1)}}, 1},
		{"ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"flag"}}}, -1},
		{"ctx ref", toulmin.Backing{toulmin.InSpec{Name: "value", Value: toulmin.CtxRef{Path: []string{"flag"}}}}, -1},
		{"absent ctx ref", toulmin.Backing{toulmin.InSpec{Name: "value", Value: toulmin.CtxRef{Path: []string{"nope"}}}}, 1},
	}
	for _, c := range cases {
		v, ev := IsNotTrue(ctx, c.backing)
		if _, isFact := ev.(toulmin.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
