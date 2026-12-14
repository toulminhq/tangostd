//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsNewsContextRule — channel-type "news" → +1, other → -1, missing·non-string → -1 with error
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsNewsContextRule(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(v any) toulmin.Backing { return toulmin.Backing{toulmin.InSpec{Name: "channel-type", Value: v}} }
	if v, ev := IsNewsContext(ctx, in("news")); v != 1 || ev != nil {
		t.Fatalf("news: %v, %v", v, ev)
	}
	if v, ev := IsNewsContext(ctx, in("general")); v != -1 || ev != nil {
		t.Fatalf("general: %v, %v", v, ev)
	}
	if v, ev := IsNewsContext(ctx, nil); v != -1 || ev == nil {
		t.Fatalf("missing: %v, %v", v, ev)
	}
	if v, ev := IsNewsContext(ctx, in(1)); v != -1 || ev == nil {
		t.Fatalf("non-string: %v, %v", v, ev)
	}
}
