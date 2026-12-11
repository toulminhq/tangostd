//ff:func feature=google type=util control=sequence
//ff:what claimsFact — claims 판정 그래프의 맥락에서 tokeninfo 문자열 claim 하나를 읽는다
package google

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// claimsFact reads one string claim of the tokeninfo map that checkClaims
// put in the claims graph context under "tokeninfo" ("" when absent).
func claimsFact(ctx toulmin.Context, key string) string {
	v, _ := ctx.Get("tokeninfo")
	info, _ := v.(map[string]any)
	return claim(info, key)
}
