//ff:func feature=diagnostic type=util control=sequence
//ff:what Require one conclusion per case
package diagnostic

import (
	"fmt"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func (d *rendering) single(rows []tangine.EvalResult, item map[string]any) error {
	if len(rows) != 1 || !(rows[0].Verdict > 0) {
		return fmt.Errorf("expected exactly one positive conclusion")
	}
	return d.render(item, rows[0].Evidence)
}
