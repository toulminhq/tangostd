//ff:func feature=policy type=rule control=sequence
//ff:what IsRateLimited: rate-limiter 가 client-ip 를 제한 중이면 +1
package policy

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// IsRateLimited is a rule: +1 when rate-limiter reports client-ip as limited,
// -1 otherwise. rate-limiter is optional (missing or nil gives -1, evidence
// nil); client-ip is required. A missing or mistyped input gives -1 with the
// input error as evidence.
func IsRateLimited(ctx toulmin.Context, backing toulmin.Backing) (float64, any) {
	limiter, err := toulmin.OptArg[RateLimiter](ctx, backing, "rate-limiter")
	if err != nil {
		return -1, err
	}
	if limiter == nil {
		return -1, nil
	}
	clientIP, err := toulmin.Arg[string](ctx, backing, "client-ip")
	if err != nil {
		return -1, err
	}
	if !limiter.IsLimited(clientIP) {
		return -1, nil
	}
	return 1, nil
}
