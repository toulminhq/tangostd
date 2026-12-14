//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what IsIPInList: client-ip 가 기준 list(IPListSpec 또는 in list)에 있으면 +1
package policy

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsIPInList is a rule: +1 when client-ip is in the IP list, -1 otherwise.
// The list is input list; it is also accepted as the typed Spec IPListSpec
// (looked up by type among backing, wins over input list). client-ip and,
// without an IPListSpec, list are required: a missing or mistyped input
// gives -1 with the input error as evidence. Addresses are compared as IPs
// (sameIP: "::ffff:10.0.0.1" is "10.0.0.1"); an empty client-ip is never in
// the list.
func IsIPInList(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	var list []string
	var err error
	if ls, ok := backing.Find("IPListSpec").(*IPListSpec); ok {
		list = ls.List
	} else if list, err = toulmin.Arg[[]string](ctx, backing, "list"); err != nil {
		return -1, err
	}
	clientIP, err := toulmin.Arg[string](ctx, backing, "client-ip")
	if err != nil {
		return -1, err
	}
	for _, ip := range list {
		if sameIP(ip, clientIP) {
			return 1, nil
		}
	}
	return -1, nil
}
