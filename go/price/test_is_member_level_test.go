//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestIsMemberLevel — tests IsMemberLevel rule
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsMemberLevel(t *testing.T) {
	in := toulmin.InSpec{Name: "membership", Path: []string{"membership"}}
	tests := []struct {
		name       string
		membership string
		level      string
		want       float64
	}{
		{"basic match", "basic", "basic", 1},
		{"vip match", "vip", "vip", 1},
		{"mismatch", "basic", "gold", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("membership", tt.membership)
			mb := &MemberSpec{Level: tt.level, Discount: &DiscountSpec{Name: tt.level, Rate: 0.1}}
			got, _ := IsMemberLevel(ctx, toulmin.Backing{in, mb})
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
