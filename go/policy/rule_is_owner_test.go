//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsOwnerRule — IsOwner: 소유자 +1, 다른 사람·user 없음 -1, 입력 오류
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsOwnerRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("user", &testUser{ID: "u1"})
	ctx.Set("userID", "u1")
	ctx.Set("resourceOwner", "u1")
	ctx.Set("otherOwner", "u2")
	user := toulmin.InSpec{Name: "user", Path: []string{"user"}}
	userID := toulmin.InSpec{Name: "user-id", Path: []string{"userID"}}
	owner := toulmin.InSpec{Name: "resource-owner", Path: []string{"resourceOwner"}}
	other := toulmin.InSpec{Name: "resource-owner", Path: []string{"otherOwner"}}
	tests := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"owner", toulmin.Backing{&OwnerSpec{}, user, userID, owner}, 1, false},
		{"not owner", toulmin.Backing{user, userID, other}, -1, false},
		{"no user", toulmin.Backing{userID, owner}, -1, false},
		{"user-id missing", toulmin.Backing{user, owner}, -1, true},
		{"resource-owner missing", toulmin.Backing{user, userID}, -1, true},
	}
	for _, tt := range tests {
		got, ev := IsOwner(ctx, tt.backing)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
