//ff:func feature=feature type=rule control=sequence
//ff:what TestIsInternalStaff_NonMapAttributes — non-map attributes and a non-bool attribute give -1
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInternalStaff_NonMapAttributes(t *testing.T) {
	backing := toulmin.Backing{toulmin.InSpec{Name: "internal", Path: []string{"attributes", "internal"}}}
	ctx := toulmin.NewContext()
	ctx.Set("attributes", "not-a-map")
	if got, ev := IsInternalStaff(ctx, backing); got != -1 || ev != nil {
		t.Errorf("non-map: got %v, %v, want -1, nil", got, ev)
	}
	ctx.Set("attributes", map[string]any{"internal": "yes"})
	if got, ev := IsInternalStaff(ctx, backing); got != -1 || ev == nil {
		t.Errorf("non-bool: got %v, %v, want -1 with error", got, ev)
	}
}
