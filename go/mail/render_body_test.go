//ff:func feature=mail type=util control=iteration dimension=1
//ff:what TestRenderBody — data를 dot으로 템플릿을 실행하고, 파싱·실행 오류는 오류
package mail

import (
	"testing"
)

// TestRenderBody covers every branch of renderBody: a parse error, an
// execution error, and a rendered body.
func TestRenderBody(t *testing.T) {
	cases := []struct {
		name    string
		src     string
		data    map[string]any
		want    string
		wantErr bool
	}{
		{"parse error", "{{.name", nil, "", true},
		{"execution error", "{{.name.first}}", map[string]any{"name": 1}, "", true},
		{"rendered", "Hi {{.name}}", map[string]any{"name": "Kim"}, "Hi Kim", false},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, err := renderBody(c.src, c.data)
			if (err != nil) != c.wantErr || got != c.want {
				t.Errorf("renderBody = (%q, %v), want (%q, wantErr %v)", got, err, c.want, c.wantErr)
			}
		})
	}
}
