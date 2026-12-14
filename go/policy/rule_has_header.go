//ff:func feature=policy type=rule control=sequence
//ff:what HasHeader: headers 에 기준 header(HeaderSpec 또는 in header) 값이 비어 있지 않으면 +1
package policy

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// HasHeader is a rule: +1 when headers holds a non-empty value for the
// header name, -1 otherwise. The header name is input header; it is also
// accepted as the typed Spec HeaderSpec (looked up by type among backing, wins
// over input header). headers is optional (missing means none). A missing
// header name or a mistyped input gives -1 with the input error as evidence.
func HasHeader(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	name := ""
	var err error
	if hs, ok := backing.Find("HeaderSpec").(*HeaderSpec); ok {
		name = hs.Header
	} else if name, err = toulmin.Arg[string](ctx, backing, "header"); err != nil {
		return -1, err
	}
	headers, err := toulmin.OptArg[map[string]string](ctx, backing, "headers")
	if err != nil {
		return -1, err
	}
	if headers[name] == "" {
		return -1, nil
	}
	return 1, nil
}
