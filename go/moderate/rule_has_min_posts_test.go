//ff:func feature=moderate type=rule control=sequence
//ff:what TestHasMinPostsRule — post-count vs MinPostsSpec (by type) or input min-posts (int64 literal); input errors are -1 with evidence
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasMinPostsRule(t *testing.T) {
	ctx := toulmin.NewContext()
	count := func(v any) toulmin.InSpec { return toulmin.InSpec{Name: "post-count", Value: v} }
	minIn := func(v any) toulmin.InSpec { return toulmin.InSpec{Name: "min-posts", Value: v} }
	if v, ev := HasMinPosts(ctx, toulmin.Backing{count(10), &MinPostsSpec{MinPosts: 10}}); v != 1 || ev != nil {
		t.Fatalf("spec equal: %v, %v", v, ev)
	}
	if v, ev := HasMinPosts(ctx, toulmin.Backing{&MinPostsSpec{MinPosts: 10}, count(5), minIn(int64(1))}); v != -1 || ev != nil {
		t.Fatalf("spec wins, below: %v, %v", v, ev)
	}
	if v, ev := HasMinPosts(ctx, toulmin.Backing{count(int64(100)), minIn(int64(10))}); v != 1 || ev != nil {
		t.Fatalf("input above: %v, %v", v, ev)
	}
	if v, ev := HasMinPosts(ctx, toulmin.Backing{count(100)}); v != -1 || ev == nil {
		t.Fatalf("no criterion: %v, %v", v, ev)
	}
	if v, ev := HasMinPosts(ctx, toulmin.Backing{count("many"), &MinPostsSpec{MinPosts: 10}}); v != -1 || ev == nil {
		t.Fatalf("non-number count: %v, %v", v, ev)
	}
}
