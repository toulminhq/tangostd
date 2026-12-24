//ff:func feature=diagnostic type=util control=sequence
//ff:what Compile a catalog message or fall back to its summary
package diagnostic

import (
	"fmt"
	"text/template"
)

func (d *rendering) prepare() error {
	if d.entry["severity"] == "" {
		return fmt.Errorf("diagnostic: missing severity for %q", d.code)
	}
	msg := d.entry["message"]
	if msg == "" {
		msg = d.entry["summary"]
		if msg != "" {
			d.message = template.Must(template.New(d.code).Parse("{{.Summary}}"))
			return nil
		}
	}
	if msg == "" {
		return fmt.Errorf("diagnostic: missing message for %q", d.code)
	}
	var err error
	d.message, err = template.New(d.code).Option("missingkey=error").Parse(msg)
	return err
}
