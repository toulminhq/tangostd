//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsInRoleRule — IsInRole: RoleSpec·in role 두 경로, user 없음, 입력 오류
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInRoleRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("user", &testUser{ID: "u1", Role: "admin"})
	ctx.Set("role", "admin")
	user := toulmin.InSpec{Name: "user", Path: []string{"user"}}
	userRole := toulmin.InSpec{Name: "user-role", Path: []string{"role"}}
	tests := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"RoleSpec match", toulmin.Backing{user, userRole, &RoleSpec{Role: "admin"}}, 1, false},
		{"RoleSpec mismatch", toulmin.Backing{&RoleSpec{Role: "editor"}, user, userRole}, -1, false},
		{"RoleSpec wins over in role", toulmin.Backing{user, userRole, toulmin.InSpec{Name: "role", Value: "editor"}, &RoleSpec{Role: "admin"}}, 1, false},
		{"in role match", toulmin.Backing{user, userRole, toulmin.InSpec{Name: "role", Value: "admin"}}, 1, false},
		{"in role mismatch", toulmin.Backing{user, userRole, toulmin.InSpec{Name: "role", Value: "editor"}}, -1, false},
		{"no user", toulmin.Backing{userRole, &RoleSpec{Role: "admin"}}, -1, false},
		{"user-role missing", toulmin.Backing{user, &RoleSpec{Role: "admin"}}, -1, true},
		{"role missing", toulmin.Backing{user, userRole}, -1, true},
		{"role wrong type", toulmin.Backing{user, userRole, toulmin.InSpec{Name: "role", Value: true}}, -1, true},
		{"role number vs name", toulmin.Backing{user, userRole, toulmin.InSpec{Name: "role", Value: int64(1)}}, -1, false},
	}
	for _, tt := range tests {
		got, ev := IsInRole(ctx, tt.backing)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
