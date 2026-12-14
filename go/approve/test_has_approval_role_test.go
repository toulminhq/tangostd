//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestHasApprovalRole — tests HasApprovalRole rule
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasApprovalRole(t *testing.T) {
	tests := []struct {
		name string
		role string
		have string
		want float64
	}{
		{"match", "finance", "finance", 1},
		{"mismatch", "finance", "manager", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ab := &ApproverSpec{Role: tt.role}
			ctx := toulmin.NewContext()
			ctx.Set("approverRole", tt.have)
			in := toulmin.InSpec{Name: "approver-role", Path: []string{"approverRole"}}
			got, _ := HasApprovalRole(ctx, toulmin.Backing{in, ab})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
