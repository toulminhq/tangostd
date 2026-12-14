//ff:func feature=state type=rule control=sequence
//ff:what IsOwner: user-id 가 resource-owner-id 와 값이 같으면 +1 (int64 5 = "5" = json.Number "5")
package state

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsOwner is a rule: +1 when user-id equals resource-owner-id by value, -1
// otherwise. Each ID may be a string, json.Number, integer or float:
// int64(5), "5" and json.Number("5") are equal; "05" or "5.0" is not 5 (see
// scalarForm). Both inputs are required: a missing input, or one that is not
// a string or number, gives -1 with the input error as evidence; a nil or
// empty ID gives -1, evidence nil. OwnerSpec carries no criterion, so it is
// accepted but not read.
func IsOwner(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	userID, err := scalarArg(ctx, backing, "user-id")
	if err != nil {
		return -1, err
	}
	owner, err := scalarArg(ctx, backing, "resource-owner-id")
	if err != nil {
		return -1, err
	}
	if userID == "" || userID != owner {
		return -1, nil
	}
	return 1, nil
}
