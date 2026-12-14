//ff:func feature=moderate type=rule control=sequence
//ff:what TestHasMinPosts_Branches — no criterion and a non-Author author give -1 with evidence
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasMinPosts_Branches(t *testing.T) {
	count := toulmin.InSpec{Name: "post-count", Path: []string{"author", "PostCount"}}
	t.Run("NoCriterion", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("author", &Author{PostCount: 100})
		got, ev := HasMinPosts(ctx, toulmin.Backing{count})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})

	t.Run("NonAuthor", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("author", "not-an-author")
		got, ev := HasMinPosts(ctx, toulmin.Backing{count, &MinPostsSpec{MinPosts: 10}})
		if got != -1 || ev == nil {
			t.Errorf("got %v, %v, want -1 with error", got, ev)
		}
	})
}
