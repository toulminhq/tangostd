//ff:func feature=diagnostic type=util control=sequence
//ff:what Render one named judgment into the shared ordered diagnostic list
package diagnostic

import (
	"fmt"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// FromJudgment appends a finding per positive case or per matching All/Any item.
// The caller supplies the stable case code. Neither rule nor item names are parsed.
// The shared destination survives Each scopes. An error leaves it unchanged.
func FromJudgment(ctx toulmin.Context, b toulmin.Backing) error {
	result, err := toulmin.Arg[map[string]any](ctx, b, "result")
	if err != nil {
		return err
	}
	v, ok := result["verdict"].(float64)
	if !ok {
		return fmt.Errorf("diagnostic: missing verdict")
	}
	if v <= 0 {
		return nil
	}
	code, err := toulmin.Arg[string](ctx, b, "code")
	if err != nil {
		return err
	}
	catalog, err := toulmin.Arg[map[string]map[string]string](ctx, b, "catalog")
	if err != nil {
		return err
	}
	out, err := toulmin.Arg[*[]map[string]string](ctx, b, "findings")
	if err != nil {
		return err
	}
	if out == nil {
		return fmt.Errorf("diagnostic: nil destination")
	}
	subject, err := toulmin.OptArg[string](ctx, b, "subject")
	if err != nil {
		return err
	}
	facts, err := toulmin.OptArg[map[string]any](ctx, b, "facts")
	if err != nil {
		return err
	}
	items, err := toulmin.OptArg[[]map[string]any](ctx, b, "items")
	if err != nil {
		return err
	}
	rows, ok := result["results"].([]toulmin.EvalResult)
	if !ok {
		return fmt.Errorf("diagnostic %s: missing results", code)
	}
	d := rendering{code: code, entry: catalog[code], subject: subject, facts: facts}
	if err = d.prepare(); err != nil {
		return err
	}
	if _, supplied := b.Get(ctx, "items"); supplied {
		err = d.batch(rows, items)
	} else {
		err = d.single(rows, nil)
	}
	if err != nil {
		return fmt.Errorf("diagnostic %s: %w", code, err)
	}
	*out = append(*out, d.rows...)
	return nil
}
