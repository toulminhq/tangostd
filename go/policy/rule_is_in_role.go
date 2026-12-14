//ff:func feature=policy type=rule control=sequence
//ff:what IsInRole: user 가 있고 user-role 이 기준 role(RoleSpec 또는 in role)과 값이 같으면 +1
package policy

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsInRole is a rule: +1 when the input user is present and user-role equals
// the required role by value, -1 otherwise. The required role is input role;
// it is also accepted as the typed Spec RoleSpec (TANGO criterion clause or
// Go .With), which is looked up by type among backing and wins over input role.
// Roles may be strings, json.Numbers, integers or floats compared like
// IsOwner's IDs (int64 2 = "2"). user is optional (missing or nil gives -1,
// evidence nil); user-role and, without a RoleSpec, role are required: a
// missing input, or one that is not a string or number, gives -1 with the
// input error as evidence; a nil or empty role gives -1, evidence nil.
func IsInRole(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	user, _ := backing.Get(ctx, "user")
	if isNilValue(user) {
		return -1, nil
	}
	userRole, err := scalarArg(ctx, backing, "user-role")
	if err != nil {
		return -1, err
	}
	want := ""
	if rs, ok := backing.Find("RoleSpec").(*RoleSpec); ok {
		want = rs.Role
	} else if want, err = scalarArg(ctx, backing, "role"); err != nil {
		return -1, err
	}
	if userRole == "" || userRole != want {
		return -1, nil
	}
	return 1, nil
}
