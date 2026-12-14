//ff:func feature=price type=util control=iteration dimension=1
//ff:what TestDiscountArg — discountArg는 타입 Spec을 먼저, 없으면 discount 입력을 읽고 없음·nil·타입 오류는 오류
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestDiscountArg covers every branch of discountArg: an attached typed
// *DiscountSpec (preferred over the input), the discount input (literal and
// ctx path), and a missing, mistyped or nil discount input.
func TestDiscountArg(t *testing.T) {
	spec := &DiscountSpec{Name: "spec"}
	lit := &DiscountSpec{Name: "literal"}
	fromCtx := &DiscountSpec{Name: "ctx"}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    *DiscountSpec
		wantErr bool
	}{
		{"typed spec wins", toulmin.Backing{toulmin.InSpec{Name: "discount", Value: lit}, spec}, spec, false},
		{"discount input", toulmin.Backing{toulmin.InSpec{Name: "discount", Value: lit}}, lit, false},
		{"discount from ctx path", toulmin.Backing{toulmin.InSpec{Name: "discount", Path: []string{"discount"}}}, fromCtx, false},
		{"missing", nil, nil, true},
		{"wrong type", toulmin.Backing{toulmin.InSpec{Name: "discount", Value: "SAVE30"}}, nil, true},
		{"nil discount", toulmin.Backing{toulmin.InSpec{Name: "discount", Value: (*DiscountSpec)(nil)}}, nil, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("discount", fromCtx)
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, err := discountArg(ctx, c.backing)
			if (err != nil) != c.wantErr {
				t.Fatalf("err = %v, wantErr %v", err, c.wantErr)
			}
			if got != c.want {
				t.Errorf("got %v, want %v", got, c.want)
			}
		})
	}
}
