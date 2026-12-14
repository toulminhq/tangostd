//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsInRole — tests IsInRole rule
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInRole(t *testing.T) {
	user := toulmin.InSpec{Name: "user", Path: []string{"user"}}
	userRole := toulmin.InSpec{Name: "user-role", Path: []string{"role"}}
	tests := []struct {
		name    string
		user    any
		role    string
		ctxRole string
		want    float64
	}{
		{"match", &testUser{Role: "admin"}, "admin", "admin", 1},
		{"mismatch", &testUser{Role: "user"}, "admin", "user", -1},
		{"nil user", nil, "admin", "", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("user", tt.user)
			ctx.Set("role", tt.ctxRole)
			got, _ := IsInRole(ctx, toulmin.Backing{user, userRole, &RoleSpec{Role: tt.role}})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
