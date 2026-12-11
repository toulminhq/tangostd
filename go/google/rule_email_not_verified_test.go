//ff:func feature=google type=rule control=iteration dimension=1
//ff:what TestEmailNotVerified — email-verified가 정확히 "true"면 -1, 아니면 +1(email not verified)
package google

import (
	"fmt"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestEmailNotVerified covers both branches of emailNotVerified.
func TestEmailNotVerified(t *testing.T) {
	cases := []struct {
		name string
		info map[string]any
		want float64
	}{
		{"verified", map[string]any{"email-verified": "true"}, -1},
		{"not verified", map[string]any{"email-verified": "false"}, 1},
		{"upper case", map[string]any{"email-verified": "TRUE"}, 1},
	}
	for _, c := range cases {
		ctx := toulmin.NewContext()
		ctx.Set("tokeninfo", c.info)
		got, ev := emailNotVerified(ctx, nil)
		want := "<nil>"
		if c.want == 1 {
			want = "google: email not verified"
		}
		if got != c.want || fmt.Sprint(ev) != want {
			t.Errorf("%s: emailNotVerified = (%v, %v), want (%v, %s)", c.name, got, ev, c.want, want)
		}
	}
}
