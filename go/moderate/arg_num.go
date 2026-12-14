//ff:func feature=moderate type=util control=selection
//ff:what argNum — reads a required numeric input as float64 (accepts float64, int64 and int; NaN and ±Inf are errors)
package moderate

import (
	"fmt"
	"math"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// argNum reads the input name (see toulmin.Backing.Get) as a float64. TANGO
// numeric literals arrive as int64 while ctx facts may be float64 or int, so
// all three are accepted. A missing input or any other type (nil included) is
// an error, and so is NaN or ±Inf (every comparison with NaN is false).
func argNum(ctx toulmin.Context, backing toulmin.Backing, name string) (float64, error) {
	v, ok := backing.Get(ctx, name)
	if !ok {
		return 0, fmt.Errorf("moderate: missing input %q", name)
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
		return 0, fmt.Errorf("moderate: input %q: want a number, got %T", name, v)
	}
	if math.IsNaN(n) || math.IsInf(n, 0) {
		return 0, fmt.Errorf("moderate: input %q: %v is not a finite number", name, n)
	}
	return n, nil
}
