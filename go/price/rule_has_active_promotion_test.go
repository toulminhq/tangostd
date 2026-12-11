//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestHasActivePromotionInputs — HasActivePromotion의 활성·비활성과 discount·promotions 입력 오류
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestHasActivePromotionInputs covers every branch of HasActivePromotion: an
// active promotion named like the discount (typed *DiscountSpec and discount
// input, evidence = discount), an inactive or differently named one, and a
// missing discount or promotions.
func TestHasActivePromotionInputs(t *testing.T) {
	db := &DiscountSpec{Name: "blackfriday", Fixed: 5000}
	promos := toulmin.InSpec{Name: "promotions", Path: []string{"promotions"}}
	cases := []struct {
		name    string
		specs   toulmin.Specs
		want    float64
		wantEv  any
		wantErr bool
	}{
		{"typed spec active", toulmin.Specs{promos, db}, 1, db, false},
		{"discount input active", toulmin.Specs{promos, toulmin.InSpec{Name: "discount", Value: db}}, 1, db, false},
		{"not active", toulmin.Specs{promos, &DiscountSpec{Name: "summer"}}, -1, nil, false},
		{"missing discount", toulmin.Specs{promos}, -1, nil, true},
		{"missing promotions", toulmin.Specs{db}, -1, nil, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("promotions", []Promotion{{Name: "summer", Active: false}, {Name: "blackfriday", Active: true}})
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := HasActivePromotion(ctx, c.specs)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr || (!isErr && ev != c.wantEv) {
				t.Errorf("got %v, %v; want %v, %v (wantErr %v)", got, ev, c.want, c.wantEv, c.wantErr)
			}
		})
	}
}
