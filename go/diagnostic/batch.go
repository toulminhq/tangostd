//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what Pair the ordered evidence of a quantified warrant with its measured items
package diagnostic

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func (d *rendering) batch(rows []toulmin.EvalResult, items []map[string]any) error {
	if len(rows) != 1 || rows[0].Verdict <= 0 {
		return fmt.Errorf("expected one active quantified warrant")
	}
	results, ok := rows[0].Evidence.([]toulmin.EvalResult)
	if !ok || len(results) != len(items) {
		return fmt.Errorf("item/evidence mismatch")
	}
	for i, res := range results {
		if res.Verdict <= 0 {
			continue
		}
		if err := d.render(items[i], res.Evidence); err != nil {
			return err
		}
	}
	return nil
}
