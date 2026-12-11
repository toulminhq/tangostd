//ff:func feature=approve type=engine control=sequence
//ff:what TestFlow_CEOOverride — tests CEO override defeats budget frozen
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFlow_CEOOverride(t *testing.T) {

	g := toulmin.NewGraph("expense:finance")
	budget := g.Rule(IsUnderBudget).
		With(toulmin.InSpec{Name: "amount", Path: []string{"amount"}}).
		With(toulmin.InSpec{Name: "budget", Path: []string{"budget"}})
	frozen := g.Counter(IsBudgetFrozen).
		With(toulmin.InSpec{Name: "budget", Path: []string{"budget"}})
	ceo := g.Except(IsCEOOverride).
		With(toulmin.InSpec{Name: "approver-role", Path: []string{"approverRole"}})
	frozen.Attacks(budget)
	ceo.Attacks(frozen)

	f := NewFlow("expense").AddStep("finance", g)

	req := &ApprovalRequest{Amount: 5000}
	result, err := f.Evaluate(req, func(step string) *ApprovalContext {
		return &ApprovalContext{
			Approver:     &testApprover{Role: "ceo"},
			ApproverRole: "ceo",
			Budget:       &Budget{Remaining: 10000, Frozen: true},
		}
	})
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !result.Approved {
		t.Error("expected approved (CEO override defeats frozen)")
	}
}
