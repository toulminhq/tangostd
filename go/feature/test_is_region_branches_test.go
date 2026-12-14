//ff:func feature=feature type=rule control=sequence
//ff:what TestIsRegion_Branches — no criterion and non-string region give -1 with evidence
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsRegion_Branches(t *testing.T) {
	user := toulmin.InSpec{Name: "user-region", Path: []string{"region"}}
	t.Run("NoCriterion", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("region", "KR")
		got, ev := IsRegion(ctx, toulmin.Backing{user})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})

	t.Run("NonStringRegion", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("region", 123)
		got, ev := IsRegion(ctx, toulmin.Backing{user, &RegionSpec{Region: "KR"}})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})
}
