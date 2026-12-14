//ff:func feature=approve type=engine control=sequence
//ff:what TestFlowEvaluateOrder — 승인자 역할을 만족해도 예산 동결로 기각된 활성 판정이 있으면 순서와 무관하게 거절한다
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestFlowEvaluateOrder(t *testing.T) {
	check := func(roleFirst bool) {
		g := toulmin.NewGraph("expense")
		addRole := func() {
			g.Rule(HasApprovalRole).
				With(toulmin.InSpec{Name: "approver-role", Path: []string{"approverRole"}}).
				With(&ApproverSpec{Role: "manager"})
		}
		if roleFirst {
			addRole()
		}
		budget := g.Rule(IsUnderBudget).
			With(toulmin.InSpec{Name: "amount", Path: []string{"amount"}}).
			With(toulmin.InSpec{Name: "budget", Path: []string{"budget"}})
		if !roleFirst {
			addRole()
		}
		g.Counter(IsBudgetFrozen).
			With(toulmin.InSpec{Name: "budget", Path: []string{"budget"}}).
			Attacks(budget)

		flow := NewFlow("expense").AddStep("manager", g)
		result, err := flow.Evaluate(&ApprovalRequest{Amount: 10}, func(string) *ApprovalContext {
			return &ApprovalContext{ApproverRole: "manager", Budget: &Budget{Remaining: 20, Frozen: true}}
		})
		if err != nil {
			t.Fatal(err)
		}
		if result.Approved || len(result.Steps) != 1 || result.Steps[0].Verdict != 0 || len(result.Steps[0].Trace) != 3 {
			t.Errorf("roleFirst=%v got %+v, want rejection with both warrants and the counter traced", roleFirst, result)
		}
	}
	check(true)
	check(false)
}
