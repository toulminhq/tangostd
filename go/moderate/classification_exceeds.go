//ff:func feature=moderate type=util control=sequence
//ff:what classificationExceeds — compare the selected classifier score against its strict threshold
package moderate

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// The named rules prepend their fixed criteria so caller inputs cannot override them.
func classificationExceeds(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	category, err := toulmin.Arg[string](ctx, backing, "category")
	if err != nil {
		return -1, err
	}
	threshold, err := toulmin.Arg[float64](ctx, backing, "threshold")
	if err != nil {
		return -1, err
	}
	score, err := classify(ctx, backing, category)
	if err != nil {
		return -1, err
	}
	if score <= threshold {
		return -1, score
	}
	return 1, score
}
