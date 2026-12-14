//ff:func feature=feature type=rule control=sequence
//ff:what TestIsInternalStaffRule — internal true → +1, false·missing → -1, non-bool → -1 with error
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInternalStaffRule(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "internal", Value: v}} }
	if v, ev := IsInternalStaff(ctx, in(true)); v != 1 || ev != nil {
		t.Fatalf("true: %v, %v", v, ev)
	}
	if v, ev := IsInternalStaff(ctx, in(false)); v != -1 || ev != nil {
		t.Fatalf("false: %v, %v", v, ev)
	}
	if v, ev := IsInternalStaff(ctx, nil); v != -1 || ev != nil {
		t.Fatalf("missing: %v, %v", v, ev)
	}
	if v, ev := IsInternalStaff(ctx, in("yes")); v != -1 || ev == nil {
		t.Fatalf("non-bool: %v, %v", v, ev)
	}
}
