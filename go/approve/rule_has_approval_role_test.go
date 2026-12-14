//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestHasApprovalRoleInputs — HasApprovalRole의 입력 오류·ApproverSpec 경로·role 입력 경로
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestHasApprovalRoleInputs covers every branch of HasApprovalRole: a
// missing approver-role, the criterion from a typed *ApproverSpec (match and
// mismatch), the criterion from the role input (match, mismatch, missing),
// and approver-role read from a ctx path.
func TestHasApprovalRoleInputs(t *testing.T) {
	have := toulmin.InSpec{Name: "approver-role", Value: "finance"}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"missing approver-role", toulmin.Backing{&ApproverSpec{Role: "finance"}}, -1, true},
		{"spec match", toulmin.Backing{have, &ApproverSpec{Role: "finance"}}, 1, false},
		{"spec mismatch", toulmin.Backing{have, &ApproverSpec{Role: "manager"}}, -1, false},
		{"role input match", toulmin.Backing{have, toulmin.InSpec{Name: "role", Value: "finance"}}, 1, false},
		{"role input mismatch", toulmin.Backing{have, toulmin.InSpec{Name: "role", Value: "ceo"}}, -1, false},
		{"role input missing", toulmin.Backing{have}, -1, true},
		{"approver-role from ctx path", toulmin.Backing{
			toulmin.InSpec{Name: "approver-role", Path: []string{"approverRole"}},
			&ApproverSpec{Role: "manager"},
		}, 1, false},
	}
	ctx := toulmin.NewContext()
	ctx.Set("approverRole", "manager")
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := HasApprovalRole(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
