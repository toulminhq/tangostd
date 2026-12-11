//ff:func feature=approve type=engine control=sequence
//ff:what TestFlow_AllPassed — tests approval flow when all steps pass
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFlow_AllPassed(t *testing.T) {
	org := &mockOrgTree{managers: map[string]string{"emp-1": "mgr-1"}}

	g := toulmin.NewGraph("expense:manager")
	g.Rule(IsDirectManager).
		With(toulmin.InSpec{Name: "org-tree", Path: []string{"orgTree"}}).
		With(toulmin.InSpec{Name: "approver-id", Path: []string{"approverID"}}).
		With(toulmin.InSpec{Name: "requester-id", Path: []string{"requesterID"}})
	g.Rule(IsUnderBudget).
		With(toulmin.InSpec{Name: "amount", Path: []string{"amount"}}).
		With(toulmin.InSpec{Name: "budget", Path: []string{"budget"}})

	f := NewFlow("expense").AddStep("manager", g)

	req := &ApprovalRequest{Amount: 5000, RequesterID: "emp-1"}
	result, err := f.Evaluate(req, func(step string) *ApprovalContext {
		return &ApprovalContext{
			Approver:   &testApprover{ID: "mgr-1"},
			ApproverID: "mgr-1",
			Budget:     &Budget{Remaining: 10000},
			OrgTree:    org,
		}
	})
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !result.Approved {
		t.Error("expected approved")
	}
}
