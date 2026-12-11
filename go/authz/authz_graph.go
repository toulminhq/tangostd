//ff:func feature=authz type=engine control=sequence
//ff:what newAuthzGraph — authz 판정 그래프: 일반 규칙 denyByDefault 를 OPA 허용(policyAllows)이 반박하고 DISABLE_AUTHZ(authzDisabled)가 무효로 한다
package authz

import "github.com/toulminhq/toulmin/go/pkg/toulmin"

// authzGraph is the judgment Check evaluates. A variable so a test can swap
// in a graph whose evaluation fails.
var authzGraph = newAuthzGraph()

// newAuthzGraph declares deny by default: denyByDefault holds unless the OPA
// policy allows the request (the counter policyAllows) or authorization is
// switched off (the exception authzDisabled). Check allows when
// denyByDefault does not prevail.
func newAuthzGraph() *toulmin.Graph {
	g := toulmin.NewGraph("authz:check")
	deny := g.Rule(denyByDefault)
	g.Counter(policyAllows).Attacks(deny)
	g.Except(authzDisabled).Attacks(deny)
	return g
}
