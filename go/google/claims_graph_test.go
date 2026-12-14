//ff:func feature=google type=engine control=sequence
//ff:what TestClaimsGraph — 그래프 평가 오류는 그대로 오류이고, 오류 근거가 없는 거절은 일반 거절 오류다
package google

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestClaimsGraph(t *testing.T) {
	if err := firstRebuttal(nil); err == nil || err.Error() != "google: claims rejected" {
		t.Fatalf("empty trace: %v", err)
	}
	ok := func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }
	no := func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }
	cyclic := toulmin.NewGraph("cyclic")
	a, b := cyclic.Rule(ok), cyclic.Counter(no)
	a.Attacks(b)
	b.Attacks(a)
	saved := claimsGraph
	claimsGraph = cyclic
	t.Cleanup(func() { claimsGraph = saved })
	if _, err := checkClaims(validInfo(), testClientID); err == nil {
		t.Fatal("evaluation error must be returned")
	}
}
