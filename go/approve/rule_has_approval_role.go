//ff:func feature=approve type=rule control=sequence
//ff:what HasApprovalRole — rule: 결재자 역할(approver-role)이 비어 있지 않고 기준 역할과 같으면 +1, 아니면 -1
package approve

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HasApprovalRole is a rule: +1 when approver-role is not empty and equals
// the wanted role, -1 otherwise (an approver without a role never matches an
// empty wanted role). The wanted role is the Role of a typed *ApproverSpec when one
// is attached (타입 Spec ApproverSpec로도 받는다), else the role input. A
// missing or mistyped input is -1 with the input error as evidence.
func HasApprovalRole(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	have, err := toulmin.Arg[string](ctx, backing, "approver-role")
	if err != nil {
		return -1, err
	}
	var want string
	if as, ok := backing.Find("ApproverSpec").(*ApproverSpec); ok {
		want = as.Role
	} else if want, err = toulmin.Arg[string](ctx, backing, "role"); err != nil {
		return -1, err
	}
	if have == "" || have != want {
		return -1, nil
	}
	return 1, nil
}
