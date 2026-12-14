//ff:func feature=policy type=rule control=sequence
//ff:what TestIsRateLimited_Branches — covers rateLimiter and clientIP type-assertion failure branches of IsRateLimited
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsRateLimited_Branches(t *testing.T) {
	backing := toulmin.Backing{
		toulmin.InSpec{Name: "rate-limiter", Path: []string{"rateLimiter"}},
		toulmin.InSpec{Name: "client-ip", Path: []string{"clientIP"}},
	}

	t.Run("limiter wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("clientIP", "1.2.3.4")
		ctx.Set("rateLimiter", "not-a-limiter")

		got, evidence := IsRateLimited(ctx, backing)
		if got != -1 {
			t.Errorf("expected -1 when rateLimiter is not a RateLimiter, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected input error evidence, got %v", evidence)
		}
	})

	t.Run("limiter unset", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("clientIP", "1.2.3.4")

		got, evidence := IsRateLimited(ctx, backing)
		if got != -1 || evidence != nil {
			t.Errorf("expected (-1, nil) when rateLimiter is unset, got (%v, %v)", got, evidence)
		}
	})

	t.Run("clientIP wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		limiter := &mockLimiter{limited: map[string]bool{"1.2.3.4": true}}
		ctx.Set("rateLimiter", limiter)
		ctx.Set("clientIP", 12345)

		got, _ := IsRateLimited(ctx, backing)
		if got != -1 {
			t.Errorf("expected -1 when clientIP is not a string, got %v", got)
		}
	})
}
