//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestHasHeader — tests HasHeader rule
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasHeader(t *testing.T) {
	tests := []struct {
		name    string
		headers map[string]string
		header  string
		want    float64
	}{
		{"has token", map[string]string{"X-Internal-Token": "secret"}, "X-Internal-Token", 1},
		{"no token", map[string]string{}, "X-Internal-Token", -1},
		{"empty token", map[string]string{"X-Internal-Token": ""}, "X-Internal-Token", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("headers", tt.headers)
			backing := toulmin.Backing{toulmin.InSpec{Name: "headers", Path: []string{"headers"}}, &HeaderSpec{Header: tt.header}}
			got, _ := HasHeader(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
