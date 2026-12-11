//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestClaimsExp — exp claim을 다듬어 정수로 읽고, 읽히지 않으면 ok=false
package google

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestClaimsExp covers claimsExp on a parsable, a padded, a non-integer and a
// missing exp.
func TestClaimsExp(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		exp  int64
		ok   bool
	}{
		{"integer", map[string]any{"exp": "1700000000"}, 1700000000, true},
		{"padded", map[string]any{"exp": " 42 "}, 42, true},
		{"not an integer", map[string]any{"exp": "soon"}, 0, false},
		{"missing", map[string]any{}, 0, false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("tokeninfo", c.info)
			exp, ok := claimsExp(ctx)
			if exp != c.exp || ok != c.ok {
				t.Errorf("claimsExp = (%v, %v), want (%v, %v)", exp, ok, c.exp, c.ok)
			}
		})
	}
}
