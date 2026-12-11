//ff:func feature=google type=rule control=iteration dimension=1
//ff:what TestMissingIdentity — sub·email이 신원을 이루면 -1, 아니면 +1(missing subject or email)
package google

import (
	"fmt"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestMissingIdentity covers both branches of missingIdentity.
func TestMissingIdentity(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		want float64
	}{
		{"identity", map[string]any{"sub": "1", "email": "a@b.c"}, -1},
		{"blank sub", map[string]any{"sub": " ", "email": "a@b.c"}, 1},
		{"bad email", map[string]any{"sub": "1", "email": "a"}, 1},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("tokeninfo", c.info)
		got, ev := missingIdentity(ctx, nil)
		want := "<nil>"
		if c.want == 1 {
			want = "google: missing subject or email"
		}
		if got != c.want || fmt.Sprint(ev) != want {
			t.Errorf("%s: missingIdentity = (%v, %v), want (%v, %s)", c.name, got, ev, c.want, want)
		}
	}
}
