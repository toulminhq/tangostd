//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsDirectManager — tests IsDirectManager rule
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsDirectManager(t *testing.T) {
	org := &mockOrgTree{managers: map[string]string{"emp-1": "mgr-1"}}
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "org-tree", Path: []string{"orgTree"}},
		toulmin.InSpec{Name: "approver-id", Path: []string{"approverID"}},
		toulmin.InSpec{Name: "requester-id", Path: []string{"requesterID"}},
	}
	tests := []struct {
		name     string
		approver *testApprover
		want     float64
	}{
		{"is manager", &testApprover{ID: "mgr-1"}, 1},
		{"not manager", &testApprover{ID: "mgr-2"}, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("requesterID", "emp-1")
			ctx.Set("approverID", tt.approver.ID)
			ctx.Set("orgTree", org)
			got, _ := IsDirectManager(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
