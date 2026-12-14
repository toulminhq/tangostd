//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsRateLimitedRule — IsRateLimited: 제한 +1, 제한 아님·limiter 없음 -1, 입력 오류
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsRateLimitedRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("rateLimiter", &mockLimiter{limited: map[string]bool{"1.2.3.4": true}})
	ctx.Set("badLimiter", "not-a-limiter")
	limiter := toulmin.InSpec{Name: "rate-limiter", Path: []string{"rateLimiter"}}
	tests := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"limited", toulmin.Backing{limiter, toulmin.InSpec{Name: "client-ip", Value: "1.2.3.4"}}, 1, false},
		{"not limited", toulmin.Backing{limiter, toulmin.InSpec{Name: "client-ip", Value: "5.6.7.8"}}, -1, false},
		{"limiter missing", toulmin.Backing{toulmin.InSpec{Name: "client-ip", Value: "1.2.3.4"}}, -1, false},
		{"limiter wrong type", toulmin.Backing{toulmin.InSpec{Name: "rate-limiter", Path: []string{"badLimiter"}}}, -1, true},
		{"client-ip missing", toulmin.Backing{limiter}, -1, true},
	}
	for _, tt := range tests {
		got, ev := IsRateLimited(ctx, tt.backing)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
