//ff:func feature=text type=util control=sequence
//ff:what TestGenerateSlug — writes a URL-safe slug; a missing text is an error
package text

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestGenerateSlug(t *testing.T) {
	ctx := tangine.NewContext()
	err := GenerateSlug(ctx, tangine.Backing{
		tangine.InSpec{Name: "text", Value: "Hello World"},
		tangine.OutSpec{Name: "slug", Path: []string{"s"}},
	})
	if s, _ := ctx.Get("s"); err != nil || s != "hello-world" {
		t.Fatalf("slug: %v %v", err, s)
	}
	if err := GenerateSlug(ctx, tangine.Backing{}); err == nil {
		t.Fatal("missing text: want error")
	}
}
