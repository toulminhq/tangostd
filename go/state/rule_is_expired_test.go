//ff:func feature=state type=rule control=iteration dimension=1
//ff:what TestIsExpiredRule — IsExpired: ExpirySpec·in expires-at 두 경로, 지남 +1, 안 지남 -1, 입력 오류
package state

import (
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsExpiredRule(t *testing.T) {
	past := time.Now().Add(-time.Hour)
	future := time.Now().Add(time.Hour)
	ctx := toulmin.NewContext()
	ctx.Set("resource", &testResource{ExpiresAt: past})
	tests := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"ExpirySpec past", toulmin.Backing{toulmin.InSpec{Name: "from", Value: "x"}, &ExpirySpec{ExpiresAt: past}}, 1, false},
		{"ExpirySpec future", toulmin.Backing{&ExpirySpec{ExpiresAt: future}}, -1, false},
		{"ExpirySpec wins over input", toulmin.Backing{toulmin.InSpec{Name: "expires-at", Value: past}, &ExpirySpec{ExpiresAt: future}}, -1, false},
		{"in expires-at from ctx path", toulmin.Backing{toulmin.InSpec{Name: "expires-at", Path: []string{"resource", "ExpiresAt"}}}, 1, false},
		{"in expires-at future", toulmin.Backing{toulmin.InSpec{Name: "expires-at", Value: future}}, -1, false},
		{"expires-at missing", nil, -1, true},
		{"expires-at wrong type", toulmin.Backing{toulmin.InSpec{Name: "expires-at", Value: "tomorrow"}}, -1, true},
	}
	for _, tt := range tests {
		got, ev := IsExpired(ctx, tt.backing)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
