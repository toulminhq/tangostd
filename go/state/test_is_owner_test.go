//ff:func feature=state type=rule control=iteration dimension=1
//ff:what TestIsOwner — tests IsOwner rule
package state

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsOwner(t *testing.T) {
	backing := toulmin.Backing{
		&OwnerSpec{},
		toulmin.InSpec{Name: "user-id", Path: []string{"userID"}},
		toulmin.InSpec{Name: "resource-owner-id", Path: []string{"resourceOwnerID"}},
	}
	tests := []struct {
		name            string
		userID          string
		resourceOwnerID string
		want            float64
	}{
		{"owner", "u1", "u1", 1},
		{"not owner", "u1", "u2", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("userID", tt.userID)
			ctx.Set("resourceOwnerID", tt.resourceOwnerID)
			got, _ := IsOwner(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
