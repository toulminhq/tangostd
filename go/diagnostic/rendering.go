//ff:type feature=diagnostic type=model
//ff:what One diagnostic rendering transaction
package diagnostic

import "text/template"

type rendering struct {
	code, subject string
	facts         map[string]any
	entry         map[string]string
	message       *template.Template
	rows          []map[string]string
}
