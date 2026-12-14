//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsUrgentInputs — IsUrgent의 긴급·비긴급·nil 맵·bool 아닌 값·입력 오류
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsUrgentInputs covers every branch of IsUrgent: urgent (from a ctx
// path), no urgent key, a nil map, a non-bool urgent value, and a missing or
// mistyped request-metadata.
func TestIsUrgentInputs(t *testing.T) {
	meta := func(m map[string]any) toulmin.Backing {
		return toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Value: m}}
	}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"urgent from ctx path", toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Path: []string{"requestMetadata"}}}, 1, false},
		{"no urgent key", meta(map[string]any{}), -1, false},
		{"nil map", meta(nil), -1, false},
		{"non-bool urgent", meta(map[string]any{"urgent": "yes"}), -1, false},
		{"missing", nil, -1, true},
		{"wrong type", toulmin.Backing{toulmin.InSpec{Name: "request-metadata", Value: "not-a-map"}}, -1, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("requestMetadata", map[string]any{"urgent": true})
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsUrgent(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
