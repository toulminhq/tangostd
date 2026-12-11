//ff:func feature=authz type=util control=iteration dimension=1
//ff:what TestDenialReason — 거부 추적에서 counter의 근거 오류를 돌려주고, 없으면 forbidden
package authz

import (
	"errors"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestDenialReason covers denialReason: the counter's error evidence wins;
// an error on another role, a non-error evidence and an empty trace give
// "forbidden".
func TestDenialReason(t *testing.T) {
	cause := errors.New("policy said no")
	cases := []struct {
		name  string
		trace []toulmin.TraceEntry
		want  string
	}{
		{"empty trace", nil, "forbidden"},
		{"error on another role", []toulmin.TraceEntry{{Role: "rule", Evidence: cause}}, "forbidden"},
		{"counter without error", []toulmin.TraceEntry{{Role: "counter", Evidence: "text"}}, "forbidden"},
		{"counter error", []toulmin.TraceEntry{{Role: "rule"}, {Role: "counter", Evidence: cause}}, "policy said no"},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			if err := denialReason(c.trace); err == nil || err.Error() != c.want {
				t.Errorf("denialReason = %v, want %q", err, c.want)
			}
		})
	}
}
