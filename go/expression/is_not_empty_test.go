//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsNotEmpty — holds, fails, boundary, missing value, mismatched types, ctx path and CtxRef (tangdown 비어 있지 않으면)
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestIsNotEmpty(t *testing.T) {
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
		{"holds: empty string", tangine.Backing{tangine.InSpec{Name: "value", Value: ""}}, -1},
		{"fails: text", tangine.Backing{tangine.InSpec{Name: "value", Value: "x"}}, 1},
		{"holds: nil", tangine.Backing{tangine.InSpec{Name: "value", Value: nil}}, -1},
		{"boundary: zero is not empty", tangine.Backing{tangine.InSpec{Name: "value", Value: int64(0)}}, 1},
		{"boundary: space is not empty", tangine.Backing{tangine.InSpec{Name: "value", Value: " "}}, 1},
		{"missing value", tangine.Backing{}, -1},
		{"absent ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"nope"}}}, -1},
		{"type mismatch: false is not empty", tangine.Backing{tangine.InSpec{Name: "value", Value: false}}, 1},
		{"ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"grade"}}}, 1},
		{"ctx ref absent", tangine.Backing{tangine.InSpec{Name: "value", Value: tangine.CtxRef{Path: []string{"nope"}}}}, -1},
		{"ctx ref empty", tangine.Backing{tangine.InSpec{Name: "value", Value: tangine.CtxRef{Path: []string{"blank"}}}}, -1},
	}
	for _, c := range cases {
		v, ev := IsNotEmpty(ctx, c.backing)
		if _, isFact := ev.(tangine.Fact); v != c.want || !isFact {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
