//ff:func feature=moderate type=rule control=iteration dimension=1
//ff:what TestHasMinPosts — tests HasMinPosts reading the author's int post count through an InSpec ctx path, criterion as MinPostsSpec
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasMinPosts(t *testing.T) {
	tests := []struct {
		name  string
		count int
		min   int
		want  float64
	}{
		{"enough", 100, 10, 1},
		{"not enough", 5, 10, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("author", &Author{PostCount: tt.count})
			backing := toulmin.Backing{toulmin.InSpec{Name: "post-count", Path: []string{"author", "PostCount"}}, &MinPostsSpec{MinPosts: tt.min}}
			got, _ := HasMinPosts(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
