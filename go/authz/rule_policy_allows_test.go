//ff:func feature=authz type=rule control=iteration dimension=1
//ff:what TestPolicyAllows — 오류와 불확실한 판정은 거부한다
package authz

import (
	"errors"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
	"testing"
)

func TestPolicyAllows(t *testing.T) {
	t.Setenv("DISABLE_AUTHZ", "")
	defer func() { globalPolicy = nil }()
	ctx := toulmin.NewContext()
	args := toulmin.Backing{toulmin.InSpec{Name: "action", Value: "read"}, toulmin.InSpec{Name: "resource", Value: "doc"}}
	for _, tc := range []struct {
		score    float64
		evidence any
	}{{1, errors.New("failed")}, {0, nil}, {0.5, nil}, {-1, nil}} {
		globalPolicy = func(toulmin.Context, toulmin.Backing) (float64, any) { return tc.score, tc.evidence }
		if v, e := Check(ctx, args); v != -1 || e == nil {
			t.Fatalf("unexpected result %v %v", v, e)
		}
	}
}
