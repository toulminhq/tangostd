//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestClaimsFact — 문맥의 tokeninfo 맵에서 문자열 claim을 읽고, 맵이 없거나 꼴이 다르면 ""
package google

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestClaimsFact covers claimsFact with a tokeninfo map, without one, and
// with a value of another type under "tokeninfo".
func TestClaimsFact(t *testing.T) {
	cases := []struct {
		name string
		info any
		set  bool
		want string
	}{
		{"claim present", map[string]any{"aud": "app"}, true, "app"},
		{"no tokeninfo", nil, false, ""},
		{"tokeninfo not a map", "aud=app", true, ""},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			if c.set {
				ctx.Set("tokeninfo", c.info)
			}
			if got := claimsFact(ctx, "aud"); got != c.want {
				t.Errorf("claimsFact = %q, want %q", got, c.want)
			}
		})
	}
}
