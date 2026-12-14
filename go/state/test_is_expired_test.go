//ff:func feature=state type=rule control=iteration dimension=1
//ff:what TestIsExpired — tests IsExpired rule
package state

import (
	"testing"
	"time"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsExpired(t *testing.T) {
	tests := []struct {
		name string
		exp  time.Time
		want float64
	}{
		{"expired", time.Now().Add(-1 * time.Hour), 1},
		{"not expired", time.Now().Add(1 * time.Hour), -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			b := &ExpirySpec{ExpiresAt: tt.exp}
			ctx := toulmin.NewContext()
			got, _ := IsExpired(ctx, toulmin.Backing{b})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
