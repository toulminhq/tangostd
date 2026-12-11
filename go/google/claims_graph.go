//ff:func feature=google type=engine control=sequence
//ff:what newClaimsGraph — Google ID 토큰 claims 판정 그래프: 일반 규칙 googleVouches 를 aud·iss·exp·만료·email_verified·신원 반박 규칙이 공격한다
package google

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// claimsGraph is the claims judgment checkClaims evaluates. A variable so a
// test can swap in a graph whose evaluation fails.
var claimsGraph = newClaimsGraph()

// newClaimsGraph declares the claims judgment: the identity Google vouched
// for (googleVouches) is accepted unless a counter rebuts it. The counters
// are declared in reporting order — when several hold, checkClaims reports
// the first (firstRebuttal walks the trace in declaration order).
func newClaimsGraph() *toulmin.Graph {
	g := toulmin.NewGraph("google:claims")
	vouched := g.Rule(googleVouches)
	g.Counter(audienceMismatch).Attacks(vouched)
	g.Counter(unexpectedIssuer).Attacks(vouched)
	g.Counter(invalidExp).Attacks(vouched)
	g.Counter(tokenExpired).Attacks(vouched)
	g.Counter(emailNotVerified).Attacks(vouched)
	g.Counter(missingIdentity).Attacks(vouched)
	return g
}
