//ff:func feature=feature type=rule control=sequence
//ff:what TestIsBetaUserRule — beta true → +1, false·missing → -1, non-bool → -1 with error
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsBetaUserRule(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "beta", Value: v}} }
	if v, ev := IsBetaUser(ctx, in(true)); v != 1 || ev != nil {
		t.Fatalf("true: %v, %v", v, ev)
	}
	if v, ev := IsBetaUser(ctx, in(false)); v != -1 || ev != nil {
		t.Fatalf("false: %v, %v", v, ev)
	}
	if v, ev := IsBetaUser(ctx, nil); v != -1 || ev != nil {
		t.Fatalf("missing: %v, %v", v, ev)
	}
	if v, ev := IsBetaUser(ctx, in("yes")); v != -1 || ev == nil {
		t.Fatalf("non-bool: %v, %v", v, ev)
	}
}
