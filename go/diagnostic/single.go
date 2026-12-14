//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what Select one positive witness per case even when multiple warrants hold
package diagnostic

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func (d *rendering) single(rows []toulmin.EvalResult, item map[string]any) error {
	for _, r := range rows {
		if r.Verdict > 0 {
			return d.render(item, r.Evidence)
		}
	}
	return fmt.Errorf("positive verdict without positive evidence")
}
