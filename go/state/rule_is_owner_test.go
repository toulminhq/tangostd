//ff:func feature=state type=rule control=iteration dimension=1
//ff:what TestIsOwnerRule — IsOwner: 소유자 +1, 다른 사람 -1, 입력 오류
package state

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsOwnerRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("userID", "u1")
	ctx.Set("resourceOwnerID", "u1")
	userID := toulmin.InSpec{Name: "user-id", Path: []string{"userID"}}
	owner := toulmin.InSpec{Name: "resource-owner-id", Path: []string{"resourceOwnerID"}}
	tests := []struct {
		name    string
		specs   toulmin.Specs
		want    float64
		wantErr bool
	}{
		{"owner", toulmin.Specs{&OwnerSpec{}, userID, owner}, 1, false},
		{"not owner", toulmin.Specs{userID, toulmin.InSpec{Name: "resource-owner-id", Value: "u2"}}, -1, false},
		{"user-id missing", toulmin.Specs{owner}, -1, true},
		{"resource-owner-id missing", toulmin.Specs{userID}, -1, true},
	}
	for _, tt := range tests {
		got, ev := IsOwner(ctx, tt.specs)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
