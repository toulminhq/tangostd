//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestIsAlreadyDiscountedInputs — IsAlreadyDiscounted의 할인됨·안 됨·nil 맵·bool 아닌 값·입력 오류
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsAlreadyDiscountedInputs covers every branch of IsAlreadyDiscounted:
// discounted (from a ctx path), no discounted key, a nil map, a non-bool
// value, and a missing or mistyped request-metadata.
func TestIsAlreadyDiscountedInputs(t *testing.T) {
	meta := func(m map[string]any) toulmin.Backing {
		return toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Value: m}}
	}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"discounted from ctx path", toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Path: []string{"requestMetadata"}}}, 1, false},
		{"no key", meta(map[string]any{}), -1, false},
		{"nil map", meta(nil), -1, false},
		{"non-bool value", meta(map[string]any{"discounted": "yes"}), -1, false},
		{"missing", nil, -1, true},
		{"wrong type", toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Value: "not-a-map"}}, -1, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("requestMetadata", map[string]any{"discounted": true})
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsAlreadyDiscounted(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
