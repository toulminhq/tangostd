//ff:func feature=approve type=engine control=sequence
//ff:what TestFlow_StepRejected — tests approval flow when step is rejected
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFlow_StepRejected(t *testing.T) {
	org := &mockOrgTree{managers: map[string]string{"emp-1": "mgr-1"}}

	g := toulmin.NewGraph("expense:manager")
	g.Rule(IsDirectManager).
		With(toulmin.InSpec{Name: "org-tree", Path: []string{"orgTree"}}).
		With(toulmin.InSpec{Name: "approver-id", Path: []string{"approverID"}}).
		With(toulmin.InSpec{Name: "requester-id", Path: []string{"requesterID"}})

	f := NewFlow("expense").AddStep("manager", g)

	req := &ApprovalRequest{RequesterID: "emp-1"}
	result, err := f.Evaluate(req, func(step string) *ApprovalContext {
		return &ApprovalContext{
			Approver:   &testApprover{ID: "mgr-2"},
			ApproverID: "mgr-2",
			OrgTree:    org,
		}
	})
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if result.Approved {
		t.Error("expected rejected (not direct manager)")
	}
}
