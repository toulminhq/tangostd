//ff:func feature=file type=util control=iteration dimension=1
//ff:what recordBound — default only omitted bounds, never an unresolved reference
package file

import (
	"fmt"
	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func recordBound(ctx toulmin.Context, b toulmin.Backing, name string, fallback int64) (int64, error) {
	for _, spec := range b {
		in, ok := spec.(toulmin.InSpec)
		if !ok || in.Name != name {
			continue
		}
		n, err := toulmin.Arg[int64](ctx, b, name)
		if err != nil {
			return 0, err
		}
		if n < 1 {
			return 0, fmt.Errorf("file: invalid %s", name)
		}
		return n, nil
	}
	return fallback, nil
}
