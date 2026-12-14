//ff:func feature=moderate type=util control=sequence
//ff:what matchesInput — compare a typed input using the required or optional reader
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func matchesInput[T comparable](ctx toulmin.Context, backing toulmin.Backing, read func(toulmin.Context, toulmin.Backing, string) (T, error), key string, expected T) (float64, any) {
	value, err := read(ctx, backing, key)
	if err != nil {
		return -1, err
	}
	if value != expected {
		return -1, nil
	}
	return 1, nil
}
