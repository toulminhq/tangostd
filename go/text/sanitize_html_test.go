//ff:func feature=text type=util control=sequence
//ff:what TestSanitizeHTML — strips script and event handlers; a missing html is an error
package text

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestSanitizeHTML(t *testing.T) {
	ctx := tangine.NewContext()
	err := SanitizeHTML(ctx, tangine.Backing{
		tangine.InSpec{Name: "html", Value: `<p onclick="x()">hi</p><script>evil()</script>`},
		tangine.OutSpec{Name: "sanitized", Path: []string{"h"}},
	})
	if h, _ := ctx.Get("h"); err != nil || h != "<p>hi</p>" {
		t.Fatalf("sanitize: %v %v", err, h)
	}
	if err := SanitizeHTML(ctx, tangine.Backing{}); err == nil {
		t.Fatal("missing html: want error")
	}
}
