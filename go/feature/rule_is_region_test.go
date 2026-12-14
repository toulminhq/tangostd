//ff:func feature=feature type=rule control=sequence
//ff:what TestIsRegionRule — user-region vs RegionSpec (by type, among InSpecs) or input region; input errors are -1 with evidence
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsRegionRule(t *testing.T) {
	ctx := toulmin.NewContext()
	user := func(v any) toulmin.InSpec { return toulmin.InSpec{Name: "user-region", Value: v} }
	region := func(v any) toulmin.InSpec { return toulmin.InSpec{Name: "region", Value: v} }
	if v, ev := IsRegion(ctx, toulmin.Backing{user("KR"), &RegionSpec{Region: "KR"}}); v != 1 || ev != nil {
		t.Fatalf("spec match: %v, %v", v, ev)
	}
	if v, ev := IsRegion(ctx, toulmin.Backing{&RegionSpec{Region: "KR"}, user("US"), region("US")}); v != -1 || ev != nil {
		t.Fatalf("spec wins over input: %v, %v", v, ev)
	}
	if v, ev := IsRegion(ctx, toulmin.Backing{user("KR"), region("KR")}); v != 1 || ev != nil {
		t.Fatalf("input match: %v, %v", v, ev)
	}
	if v, ev := IsRegion(ctx, toulmin.Backing{user("US"), region("KR")}); v != -1 || ev != nil {
		t.Fatalf("input mismatch: %v, %v", v, ev)
	}
	if v, ev := IsRegion(ctx, toulmin.Backing{user("KR")}); v != -1 || ev == nil {
		t.Fatalf("no criterion: %v, %v", v, ev)
	}
	if v, ev := IsRegion(ctx, toulmin.Backing{user(123), &RegionSpec{Region: "KR"}}); v != -1 || ev == nil {
		t.Fatalf("non-string user-region: %v, %v", v, ev)
	}
}
