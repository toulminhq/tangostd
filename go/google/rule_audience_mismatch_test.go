//ff:func feature=google type=rule control=iteration dimension=1
//ff:what TestAudienceMismatch — aud가 문맥의 client-id와 같으면 -1, 다르면 +1(audience mismatch)
package google

import (
	"fmt"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestAudienceMismatch covers both branches of audienceMismatch.
func TestAudienceMismatch(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		want float64
	}{
		{"same audience", map[string]any{"aud": "app"}, -1},
		{"other audience", map[string]any{"aud": "other"}, 1},
		{"no aud", map[string]any{}, 1},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("tokeninfo", c.info)
		ctx.Set("client-id", "app")
		got, ev := audienceMismatch(ctx, nil)
		want := "<nil>"
		if c.want == 1 {
			want = "google: audience mismatch"
		}
		if got != c.want || fmt.Sprint(ev) != want {
			t.Errorf("%s: audienceMismatch = (%v, %v), want (%v, %s)", c.name, got, ev, c.want, want)
		}
	}
}
