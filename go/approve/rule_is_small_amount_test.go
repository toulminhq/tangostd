//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsSmallAmountInputs — IsSmallAmount의 입력 오류·ThresholdSpec 경로·max 입력 경로
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsSmallAmountInputs covers every branch of IsSmallAmount: a missing or
// non-numeric amount, the threshold from a typed *ThresholdSpec (below,
// equal, above), the threshold from the max input (int64 literal, missing),
// and amount read as a float64 from a ctx path.
func TestIsSmallAmountInputs(t *testing.T) {
	amount := toulmin.InSpec{Name: "amount", Value: int64(10000)}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"missing amount", toulmin.Backing{&ThresholdSpec{Max: 10000}}, -1, true},
		{"non-numeric amount", toulmin.Backing{toulmin.InSpec{Name: "amount", Value: "5000"}, &ThresholdSpec{Max: 10000}}, -1, true},
		{"spec small", toulmin.Backing{amount, &ThresholdSpec{Max: 20000}}, 1, false},
		{"spec equal", toulmin.Backing{amount, &ThresholdSpec{Max: 10000}}, 1, false},
		{"spec large", toulmin.Backing{amount, &ThresholdSpec{Max: 5000}}, -1, false},
		{"max input small", toulmin.Backing{amount, toulmin.InSpec{Name: "max", Value: int64(10000)}}, 1, false},
		{"max input large", toulmin.Backing{amount, toulmin.InSpec{Name: "max", Value: int64(9999)}}, -1, false},
		{"max input missing", toulmin.Backing{amount}, -1, true},
		{"amount float64 from ctx path", toulmin.Backing{
			toulmin.InSpec{Name: "amount", Path: []string{"amount"}},
			&ThresholdSpec{Max: 10000},
		}, 1, false},
	}
	ctx := toulmin.NewContext()
	ctx.Set("amount", 5000.0)
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsSmallAmount(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
