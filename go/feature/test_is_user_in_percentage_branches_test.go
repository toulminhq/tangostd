//ff:func feature=feature type=rule control=sequence
//ff:what TestIsUserInPercentage_Branches — no criterion and non-string id give -1 with evidence
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsUserInPercentage_Branches(t *testing.T) {
	id := toulmin.InSpec{Name: "user-id", Path: []string{"id"}}
	t.Run("NoCriterion", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("id", "user-123")
		got, ev := IsUserInPercentage(ctx, toulmin.Backing{id})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})

	t.Run("NonStringID", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("id", 123)
		got, ev := IsUserInPercentage(ctx, toulmin.Backing{id, &PercentageSpec{Percentage: 1.0}})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})
}
