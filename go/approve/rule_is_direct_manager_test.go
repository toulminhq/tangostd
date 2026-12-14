//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsDirectManagerInputs — IsDirectManager의 직속·비직속과 org-tree·approver-id·requester-id 입력 오류
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsDirectManagerInputs covers every branch of IsDirectManager: direct
// and not-direct managers, a missing, mistyped or nil org-tree, and a
// missing approver-id or requester-id.
func TestIsDirectManagerInputs(t *testing.T) {
	org := &mockOrgTree{managers: map[string]string{"emp-1": "mgr-1"}}
	tree := toulmin.InSpec{Name: "org-tree", Value: org}
	approver := toulmin.InSpec{Name: "approver-id", Value: "mgr-1"}
	requester := toulmin.InSpec{Name: "requester-id", Value: "emp-1"}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"direct manager", toulmin.Backing{tree, approver, requester}, 1, false},
		{"not direct manager", toulmin.Backing{tree, toulmin.InSpec{Name: "approver-id", Value: "mgr-2"}, requester}, -1, false},
		{"missing org-tree", toulmin.Backing{approver, requester}, -1, true},
		{"wrong-type org-tree", toulmin.Backing{toulmin.InSpec{Name: "org-tree", Value: "not-a-tree"}, approver, requester}, -1, true},
		{"nil org-tree", toulmin.Backing{toulmin.InSpec{Name: "org-tree", Value: nil}, approver, requester}, -1, true},
		{"missing approver-id", toulmin.Backing{tree, requester}, -1, true},
		{"missing requester-id", toulmin.Backing{tree, approver}, -1, true},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsDirectManager(toulmin.NewContext(), c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
