//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestJudge — 왼쪽 value를 Get으로, 오른쪽은 이름이 있을 때만 OptArg로 읽어 decide에 넘긴다
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestJudge covers both branches of judge: with a right-side name (read with
// OptArg, missing is nil) and without one.
func TestJudge(t *testing.T) {
	cases := []struct {
		name    string
		backing toulmin.Backing
		op      string
		rhsName string
		negate  bool
		want    float64
	}{
		{"rhs equals", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "a"}, toulmin.InSpec{Name: "target", Value: "a"}}, "equals", "target", false, 1},
		{"rhs missing", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "a"}}, "equals", "target", false, -1},
		{"no rhs, missing value", nil, "is empty", "", false, 1},
		{"no rhs, negated", toulmin.Backing{toulmin.InSpec{Name: "value", Value: "a"}}, "is empty", "", true, 1},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, _ := judge(toulmin.NewContext(), c.backing, c.op, c.rhsName, c.negate)
			if got != c.want {
				t.Errorf("judge = %v, want %v", got, c.want)
			}
		})
	}
}
