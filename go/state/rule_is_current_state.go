//ff:func feature=state type=rule control=sequence
//ff:what IsCurrentState: current-state 가 전이 요청의 from 과 값이 같으면 +1
package state

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsCurrentState is a rule: +1 when current-state equals from (the
// transition request's source state) by value, -1 otherwise. States may be
// strings, json.Numbers, integers or floats compared like IsOwner's IDs
// (int64 2 = "2"). Both inputs are required: a missing input, or one that is
// not a string or number, gives -1 with the input error as evidence; a nil
// or empty state gives -1, evidence nil.
func IsCurrentState(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	from, err := scalarArg(ctx, backing, "from")
	if err != nil {
		return -1, err
	}
	current, err := scalarArg(ctx, backing, "current-state")
	if err != nil {
		return -1, err
	}
	if current == "" || current != from {
		return -1, nil
	}
	return 1, nil
}
