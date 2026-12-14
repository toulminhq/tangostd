//ff:func feature=moderate type=util control=sequence
//ff:what TestNonFinite — 무한 신뢰 점수는 오류(-1)이고 정상 점수는 그대로 판정한다
package moderate

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNonFinite(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	if v, ev := IsTrustedUser(ctx, toulmin.Backing{in("trust-score", math.Inf(1)), in("min-score", 0.5)}); v != -1 || ev == nil {
		t.Fatalf("+Inf trust score: %v, %v", v, ev)
	}
	if v, _ := IsTrustedUser(ctx, toulmin.Backing{in("trust-score", 0.9), in("min-score", 0.5)}); v != 1 {
		t.Fatalf("trusted: %v", v)
	}
}
