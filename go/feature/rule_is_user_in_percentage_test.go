//ff:func feature=feature type=rule control=sequence
//ff:what TestIsUserInPercentageRule — user-id hash vs PercentageSpec (by type) or input percentage (float64/int64); input errors are -1 with evidence
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsUserInPercentageRule(t *testing.T) {
	ctx := toulmin.NewContext()
	id := toulmin.InSpec{Name: "user-id", Value: "user-123"}
	pct := func(v any) toulmin.InSpec { return toulmin.InSpec{Name: "percentage", Value: v} }
	h := hashPercentage("user-123")
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{&PercentageSpec{Percentage: 1.0}, id}); v != 1 || ev != nil {
		t.Fatalf("spec 100%%: %v, %v", v, ev)
	}
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{id, &PercentageSpec{Percentage: 0}}); v != -1 || ev != nil {
		t.Fatalf("spec 0%%: %v, %v", v, ev)
	}
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{id, pct(h + 0.01)}); v != 1 || ev != nil {
		t.Fatalf("input just above hash: %v, %v", v, ev)
	}
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{id, pct(h)}); v != -1 || ev != nil {
		t.Fatalf("input equal to hash: %v, %v", v, ev)
	}
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{id, pct(int64(1))}); v != 1 || ev != nil {
		t.Fatalf("int64 literal: %v, %v", v, ev)
	}
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{id}); v != -1 || ev == nil {
		t.Fatalf("no criterion: %v, %v", v, ev)
	}
	bad := toulmin.InSpec{Name: "user-id", Value: 123}
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{bad, &PercentageSpec{Percentage: 1.0}}); v != -1 || ev == nil {
		t.Fatalf("non-string user-id: %v, %v", v, ev)
	}
}
