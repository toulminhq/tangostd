//ff:func feature=google type=util control=sequence
//ff:what claimsExp — 맥락의 tokeninfo exp(Unix 초 문자열)를 정수로 읽는다 (읽히지 않으면 false)
package google

import (
	"strconv"
	"strings"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// claimsExp parses the tokeninfo exp claim (Unix seconds as a string,
// spaces trimmed). ok is false when it does not parse.
func claimsExp(ctx toulmin.Context) (exp int64, ok bool) {
	exp, err := strconv.ParseInt(strings.TrimSpace(claimsFact(ctx, "exp")), 10, 64)
	return exp, err == nil
}
