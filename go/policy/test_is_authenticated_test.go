//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsAuthenticated — tests IsAuthenticated rule
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsAuthenticated(t *testing.T) {
	tests := []struct {
		name string
		user any
		want float64
	}{
		{"authenticated", &testUser{ID: "u1"}, 1},
		{"not authenticated", nil, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("user", tt.user)
			got, _ := IsAuthenticated(ctx, toulmin.Backing{toulmin.InSpec{Name: "user", Path: []string{"user"}}})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
