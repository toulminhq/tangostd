//ff:func feature=text type=util control=sequence
//ff:what TestGenerateSlug — writes a URL-safe slug; a missing text is an error
package text

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestGenerateSlug(t *testing.T) {
	ctx := toulmin.NewContext()
	err := GenerateSlug(ctx, toulmin.Backing{
		toulmin.InSpec{Name: "text", Value: "Hello World"},
		toulmin.OutSpec{Name: "slug", Path: []string{"s"}},
	})
	if s, _ := ctx.Get("s"); err != nil || s != "hello-world" {
		t.Fatalf("slug: %v %v", err, s)
	}
	if err := GenerateSlug(ctx, toulmin.Backing{}); err == nil {
		t.Fatal("missing text: want error")
	}
}
