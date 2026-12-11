//ff:func feature=google type=rule control=iteration dimension=1
//ff:what TestUnexpectedIssuer — iss가 accounts.google.com(https 있든 없든)이면 -1, 아니면 +1(unexpected issuer)
package google

import (
	"fmt"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestUnexpectedIssuer covers every branch of unexpectedIssuer.
func TestUnexpectedIssuer(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		want float64
	}{
		{"bare issuer", map[string]any{"iss": "accounts.google.com"}, -1},
		{"https issuer", map[string]any{"iss": "https://accounts.google.com"}, -1},
		{"http issuer", map[string]any{"iss": "http://accounts.google.com"}, 1},
		{"other issuer", map[string]any{"iss": "evil.example"}, 1},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("tokeninfo", c.info)
		got, ev := unexpectedIssuer(ctx, nil)
		want := "<nil>"
		if c.want == 1 {
			want = "google: unexpected issuer"
		}
		if got != c.want || fmt.Sprint(ev) != want {
			t.Errorf("%s: unexpectedIssuer = (%v, %v), want (%v, %s)", c.name, got, ev, c.want, want)
		}
	}
}
