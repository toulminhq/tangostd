//ff:func feature=mail type=util control=sequence
//ff:what renderBody — text/template 본문 소스를 data 로 실행한다 (파싱·실행 오류는 오류)
package mail

import (
	"strings"
	"text/template"
)

// renderBody executes src as a text/template with data as dot.
func renderBody(src string, data map[string]any) (string, error) {
	tmpl, err := template.New("body").Parse(src)
	if err != nil {
		return "", err
	}
	var b strings.Builder
	if err := tmpl.Execute(&b, data); err != nil {
		return "", err
	}
	return b.String(), nil
}
