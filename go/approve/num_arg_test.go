//ff:func feature=approve type=util control=iteration dimension=1
//ff:what TestNumArg — numArg는 float64·int64·int를 float64로 읽고, 없거나 nil이거나 다른 타입이거나 NaN·무한이면 오류
package approve

import (
	"math"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestNumArg covers every branch of numArg: a missing input, each accepted
// numeric type, a nil or non-numeric value, and NaN or ±Inf.
func TestNumArg(t *testing.T) {
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"missing", nil, 0, true},
		{"float64", toulmin.Backing{toulmin.InSpec{Name: "n", Value: 1.5}}, 1.5, false},
		{"int64", toulmin.Backing{toulmin.InSpec{Name: "n", Value: int64(7)}}, 7, false},
		{"int", toulmin.Backing{toulmin.InSpec{Name: "n", Value: 3}}, 3, false},
		{"nil", toulmin.Backing{toulmin.InSpec{Name: "n", Value: nil}}, 0, true},
		{"string", toulmin.Backing{toulmin.InSpec{Name: "n", Value: "5"}}, 0, true},
		{"NaN", toulmin.Backing{toulmin.InSpec{Name: "n", Value: math.NaN()}}, 0, true},
		{"+Inf", toulmin.Backing{toulmin.InSpec{Name: "n", Value: math.Inf(1)}}, 0, true},
	}
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, err := numArg(toulmin.NewContext(), c.backing, "n")
			if (err != nil) != c.wantErr {
				t.Fatalf("err = %v, wantErr %v", err, c.wantErr)
			}
			if got != c.want {
				t.Errorf("got %v, want %v", got, c.want)
			}
		})
	}
}
