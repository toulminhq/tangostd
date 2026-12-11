//ff:func feature=google type=rule control=iteration dimension=1
//ff:what TestTokenExpired — exp가 now보다 뒤거나 읽히지 않으면 -1, now 이하면 +1(token expired)
package google

import (
	"fmt"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestTokenExpired covers every branch of tokenExpired: an unparsable exp
// (invalidExp's to report), a future exp, and an exp at or before now.
func TestTokenExpired(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		want float64
	}{
		{"future", map[string]any{"exp": "1001"}, -1},
		{"unparsable", map[string]any{"exp": "x"}, -1},
		{"now", map[string]any{"exp": "1000"}, 1},
		{"past", map[string]any{"exp": "999"}, 1},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("tokeninfo", c.info)
		ctx.Set("now", int64(1000))
		got, ev := tokenExpired(ctx, nil)
		want := "<nil>"
		if c.want == 1 {
			want = "google: token expired"
		}
		if got != c.want || fmt.Sprint(ev) != want {
			t.Errorf("%s: tokenExpired = (%v, %v), want (%v, %s)", c.name, got, ev, c.want, want)
		}
	}
}
