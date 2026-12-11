//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNonFinite — "NaN"·"Inf" 문자열은 수가 아니므로 수 비교가 성립하지 않는다 (유한한 수는 그대로)
package expression

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNonFinite(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	cases := []struct {
		name  string
		rule  func(toulmin.Context, toulmin.Specs) (float64, any)
		specs toulmin.Specs
		want  float64
	}{
		{"IsGreaterThan: \"Inf\" > limit", IsGreaterThan, toulmin.Specs{in("value", "Inf"), in("target", int64(100))}, -1},
		{"IsGreaterThan: \"infinity\" > limit", IsGreaterThan, toulmin.Specs{in("value", "infinity"), in("target", int64(100))}, -1},
		{"IsLessThan: \"-Inf\" < limit", IsLessThan, toulmin.Specs{in("value", "-Inf"), in("target", int64(100))}, -1},
		{"IsAtMost: float NaN", IsAtMost, toulmin.Specs{in("value", math.NaN()), in("target", int64(100))}, -1},
		{"IsAtLeast: target +Inf", IsAtLeast, toulmin.Specs{in("value", int64(1)), in("target", math.Inf(1))}, -1},
		{"IsGreaterThan: finite holds", IsGreaterThan, toulmin.Specs{in("value", "101"), in("target", int64(100))}, 1},
		{"IsAtMost: finite holds", IsAtMost, toulmin.Specs{in("value", 99.5), in("target", int64(100))}, 1},
	}
	for _, c := range cases {
		if v, _ := c.rule(ctx, c.specs); v != c.want {
			t.Errorf("%s: got %v, want %v", c.name, v, c.want)
		}
	}
}
