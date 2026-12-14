//ff:func feature=feature type=util control=sequence
//ff:what TestNonFinite — NaN 롤아웃 비율은 오류(-1)이고 정상 비율은 그대로 판정한다
package feature

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNonFinite(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	if v, ev := IsUserInPercentage(ctx, toulmin.Backing{in("user-id", "u1"), in("percentage", math.Inf(1))}); v != -1 || ev == nil {
		t.Fatalf("+Inf percentage: %v, %v", v, ev)
	}
	if v, _ := IsUserInPercentage(ctx, toulmin.Backing{in("user-id", "u1"), in("percentage", 1.0)}); v != 1 {
		t.Fatalf("100%% rollout: %v", v)
	}
}
