//ff:func feature=expression type=util control=iteration dimension=2
//ff:what TestNullValue — JSON null·없는 맥락 참조인 value 도 판정한다(오류 아님): IsEmpty +1, IsNotEmpty·Equals·IsIn·IsTrue -1, IsNotTrue +1
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNullValue(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("body", map[string]any{"password": nil})
	values := map[string]toulmin.InSpec{
		"null path":      {Name: "value", Path: []string{"body", "password"}},
		"null ref":       {Name: "value", Value: toulmin.CtxRef{Path: []string{"body", "password"}}},
		"absent ref":     {Name: "value", Value: toulmin.CtxRef{Path: []string{"body", "none"}}},
		"null literal":   {Name: "value"},
		"absent ctx key": {Name: "value", Path: []string{"none"}},
	}
	target := toulmin.InSpec{Name: "target", Value: ""}
	list := toulmin.InSpec{Name: "list", Value: []any{nil, ""}}
	checks := []struct {
		op   string
		rule func(toulmin.Context, toulmin.Backing) (float64, any)
		want float64
	}{
		{"IsEmpty", IsEmpty, 1},
		{"IsNotEmpty", IsNotEmpty, -1},
		{"Equals", Equals, -1},
		{"IsIn", IsIn, -1},
		{"IsTrue", IsTrue, -1},
		{"IsNotTrue", IsNotTrue, 1},
	}
	for name, v := range values {
		for _, c := range checks {
			if got, _ := c.rule(ctx, toulmin.Backing{v, target, list}); got != c.want {
				t.Errorf("%s %s: got %v, want %v", name, c.op, got, c.want)
			}
		}
	}
}
