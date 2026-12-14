//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsEducationalRule — channel-type "education" → +1, other → -1, missing·non-string → -1 with error
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsEducationalRule(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "channel-type", Value: v}} }
	if v, ev := IsEducational(ctx, in("education")); v != 1 || ev != nil {
		t.Fatalf("education: %v, %v", v, ev)
	}
	if v, ev := IsEducational(ctx, in("general")); v != -1 || ev != nil {
		t.Fatalf("general: %v, %v", v, ev)
	}
	if v, ev := IsEducational(ctx, nil); v != -1 || ev == nil {
		t.Fatalf("missing: %v, %v", v, ev)
	}
	if v, ev := IsEducational(ctx, in(1)); v != -1 || ev == nil {
		t.Fatalf("non-string: %v, %v", v, ev)
	}
}
