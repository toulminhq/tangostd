//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsAdultChannelRule — age-gated true → +1, false·missing → -1, non-bool → -1 with error
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsAdultChannelRule(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "age-gated", Value: v}} }
	if v, ev := IsAdultChannel(ctx, in(true)); v != 1 || ev != nil {
		t.Fatalf("true: %v, %v", v, ev)
	}
	if v, ev := IsAdultChannel(ctx, in(false)); v != -1 || ev != nil {
		t.Fatalf("false: %v, %v", v, ev)
	}
	if v, ev := IsAdultChannel(ctx, nil); v != -1 || ev != nil {
		t.Fatalf("missing: %v, %v", v, ev)
	}
	if v, ev := IsAdultChannel(ctx, in("yes")); v != -1 || ev == nil {
		t.Fatalf("non-bool: %v, %v", v, ev)
	}
}
