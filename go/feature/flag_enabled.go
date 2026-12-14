//ff:func feature=feature type=util control=sequence
//ff:what flagEnabled — require a true boolean flag and preserve type errors
package feature

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func flagEnabled(ctx toulmin.Context, backing toulmin.Backing, key string) (float64, any) {
	enabled, err := toulmin.OptArg[bool](ctx, backing, key)
	if err != nil {
		return -1, err
	}
	if !enabled {
		return -1, nil
	}
	return 1, nil
}
