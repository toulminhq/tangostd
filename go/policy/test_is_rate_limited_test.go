//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsRateLimited — tests IsRateLimited rule
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsRateLimited(t *testing.T) {
	limiter := &mockLimiter{limited: map[string]bool{"1.2.3.4": true}}
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "rate-limiter", Path: []string{"rateLimiter"}},
		toulmin.InSpec{Name: "client-ip", Path: []string{"clientIP"}},
	}
	tests := []struct {
		name string
		ip   string
		want float64
	}{
		{"limited", "1.2.3.4", 1},
		{"not limited", "5.6.7.8", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("clientIP", tt.ip)
			ctx.Set("rateLimiter", limiter)
			got, _ := IsRateLimited(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
