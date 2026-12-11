//ff:func feature=google type=util control=iteration dimension=1
//ff:what TestFirstRebuttal — 활성화된 첫 counter의 근거 오류를 돌려주고, 없으면 claims rejected
package google

import (
	"errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestFirstRebuttal covers firstRebuttal: the first activated counter with
// an error wins; an inactive counter, another role or a non-error evidence
// is skipped, and an empty trace is the generic rejection.
func TestFirstRebuttal(t *testing.T) {
	first, second := errors.New("first"), errors.New("second")
	cases := []struct {
		name  string
		trace []toulmin.TraceEntry
		want  string
	}{
		{"empty trace", nil, "google: claims rejected"},
		{"skipped entries", []toulmin.TraceEntry{
			{Role: "rule", Activated: true, Evidence: first},
			{Role: "counter", Activated: false, Evidence: first},
			{Role: "counter", Activated: true, Evidence: "text"},
		}, "google: claims rejected"},
		{"first activated counter", []toulmin.TraceEntry{
			{Role: "counter", Activated: false, Evidence: second},
			{Role: "counter", Activated: true, Evidence: first},
			{Role: "counter", Activated: true, Evidence: second},
		}, "first"},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if err := firstRebuttal(c.trace); err == nil || err.Error() != c.want {
				t.Errorf("firstRebuttal = %v, want %q", err, c.want)
			}
		})
	}
}
