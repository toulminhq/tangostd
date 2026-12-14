//ff:func feature=moderate type=rule control=iteration dimension=1
//ff:what TestIsVerifiedUser — tests IsVerifiedUser reading the author through an InSpec ctx path
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsVerifiedUser(t *testing.T) {
	tests := []struct {
		name     string
		verified bool
		want     float64
	}{
		{"verified", true, 1},
		{"not verified", false, -1},
	}
	backing := toulmin.Backing{toulmin.InSpec{Name: "verified", Path: []string{"author", "Verified"}}}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("author", &Author{Verified: tt.verified})
			got, _ := IsVerifiedUser(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
