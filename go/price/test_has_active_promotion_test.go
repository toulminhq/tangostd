//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestHasActivePromotion — tests HasActivePromotion rule
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestHasActivePromotion(t *testing.T) {
	db := &DiscountSpec{Name: "blackfriday", Fixed: 5000}
	promos := toulmin.InSpec{Name: "promotions", Path: []string{"promotions"}}
	tests := []struct {
		name   string
		promos []Promotion
		want   float64
	}{
		{"active", []Promotion{{Name: "blackfriday", Active: true}}, 1},
		{"inactive", []Promotion{{Name: "blackfriday", Active: false}}, -1},
		{"wrong name", []Promotion{{Name: "summer", Active: true}}, -1},
		{"no promos", nil, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("promotions", tt.promos)
			got, _ := HasActivePromotion(ctx, toulmin.Backing{promos, db})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
