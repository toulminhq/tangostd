//ff:func feature=google type=rule control=sequence
//ff:what googleVouches — rule: Google tokeninfo 가 토큰을 확인해 주었다 (claims 판정 그래프의 일반 규칙, 늘 +1)
package google

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// googleVouches is the general rule of the claims graph: FetchTokeninfo got
// an answer from Google, so the identity is accepted unless a counter rule
// (audience, issuer, exp, email_verified, identity shape) rebuts it.
func googleVouches(toulmin.Context, toulmin.Backing) (float64, any) {
	return 1, nil
}
