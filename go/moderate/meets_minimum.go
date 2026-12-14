//ff:func feature=moderate type=util control=sequence
//ff:what meetsMinimum — compare a numeric input to a typed criterion or a named minimum
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

func meetsMinimum[T toulmin.Spec](ctx toulmin.Context, backing toulmin.Backing, key, minimum string, limitOf func(T) float64) (float64, any) {
	value, err := argNum(ctx, backing, key)
	if err != nil {
		return -1, err
	}
	var limit float64
	if criterion, ok := specOf[T](backing); ok {
		limit = limitOf(criterion)
	} else if limit, err = argNum(ctx, backing, minimum); err != nil {
		return -1, err
	}
	if value < limit {
		return -1, nil
	}
	return 1, nil
}
