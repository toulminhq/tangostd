//ff:func feature=google type=rule control=iteration dimension=1
//ff:what TestInvalidExp — exp가 정수면 -1, 아니면 +1(invalid exp)
package google

import (
	"fmt"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestInvalidExp covers both branches of invalidExp.
func TestInvalidExp(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		want float64
	}{
		{"integer exp", map[string]any{"exp": "1700000000"}, -1},
		{"non-integer exp", map[string]any{"exp": "tomorrow"}, 1},
		{"missing exp", map[string]any{}, 1},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("tokeninfo", c.info)
		got, ev := invalidExp(ctx, nil)
		want := "<nil>"
		if c.want == 1 {
			want = "google: invalid exp"
		}
		if got != c.want || fmt.Sprint(ev) != want {
			t.Errorf("%s: invalidExp = (%v, %v), want (%v, %s)", c.name, got, ev, c.want, want)
		}
	}
}
