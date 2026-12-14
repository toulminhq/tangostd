//ff:func feature=approve type=util control=selection
//ff:what numArg — 필수 수 입력을 float64로 읽는다 (float64·int64·int 허용, NaN·무한은 오류)
package approve

import (
	"fmt"
	"math"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// numArg reads the required input name as a number. TANGO numeric literals
// arrive as int64; Go callers and the Flow context pass float64 (amount) or
// int (approver level). Anything else, nil included, is an error, and so is
// NaN or ±Inf: every comparison with NaN is false, so "amount > max" would
// let a NaN amount pass as small.
func numArg(ctx toulmin.Context, backing toulmin.Backing, name string) (float64, error) {
	v, err := toulmin.Arg[any](ctx, backing, name)
	if err != nil {
		return 0, err
	}
	var n float64
	switch x := v.(type) {
	case float64:
		n = x
	case int64:
		n = float64(x)
	case int:
		n = float64(x)
	default:
		return 0, fmt.Errorf("approve: input %q: want a number, got %T", name, v)
	}
	if math.IsNaN(n) || math.IsInf(n, 0) {
		return 0, fmt.Errorf("approve: input %q: %v is not a finite number", name, n)
	}
	return n, nil
}
