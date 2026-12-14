//ff:func feature=moderate type=rule control=sequence
//ff:what TestIsTrustedUser_Branches — no criterion and a non-Author author give -1 with evidence
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsTrustedUser_Branches(t *testing.T) {
	score := toulmin.InSpec{Name: "trust-score", Path: []string{"author", "TrustScore"}}
	t.Run("NoCriterion", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("author", &Author{TrustScore: 0.95})
		got, ev := IsTrustedUser(ctx, toulmin.Backing{score})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})

	t.Run("NonAuthor", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("author", "not-an-author")
		got, ev := IsTrustedUser(ctx, toulmin.Backing{score, &TrustScoreSpec{MinScore: 0.9}})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})
}
