//ff:func feature=diagnostic type=util control=sequence
//ff:what Apply the message to evidence and facts without modifying the source measurements
package diagnostic

import (
	"strings"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func (d *rendering) render(item map[string]any, evidence any) error {
	if nested, ok := evidence.([]toulmin.EvalResult); ok {
		return d.single(nested, item)
	}
	subject := d.subject
	if s, ok := item["subject"].(string); ok {
		subject = s
	}
	values := map[string]any{"Summary": d.entry["summary"], "Facts": d.facts, "Item": item, "Evidence": evidence, "Subject": subject, "Code": d.code}
	var text strings.Builder
	if err := d.message.Execute(&text, values); err != nil {
		return err
	}
	d.rows = append(d.rows, map[string]string{"subject": subject, "code": d.code, "severity": d.entry["severity"], "message": text.String()})
	return nil
}
