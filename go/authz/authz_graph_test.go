//ff:func feature=authz type=engine control=sequence
//ff:what TestAuthzGraph — 그래프 평가 오류는 -1(근거 오류)이고, 근거 오류가 없는 거부는 forbidden 이다
package authz

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestAuthzGraph(t *testing.T) {
	if err := denialReason(nil); err == nil || err.Error() != "forbidden" {
		t.Fatalf("empty trace: %v", err)
	}
	ok := func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }
	no := func(toulmin.Context, toulmin.Backing) (float64, any) { return 1, nil }
	cyclic := toulmin.NewGraph("cyclic")
	a, b := cyclic.Rule(ok), cyclic.Counter(no)
	a.Attacks(b)
	b.Attacks(a)
	saved := authzGraph
	authzGraph = cyclic
	t.Cleanup(func() { authzGraph = saved })
	if v, ev := Check(toulmin.NewContext(), toulmin.Backing{}); v != -1 || ev == nil {
		t.Fatalf("evaluation error: %v %v", v, ev)
	}
}
