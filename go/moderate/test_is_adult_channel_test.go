//ff:func feature=moderate type=rule control=iteration dimension=1
//ff:what TestIsAdultChannel — tests IsAdultChannel reading the channel through an InSpec ctx path
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsAdultChannel(t *testing.T) {
	tests := []struct {
		name string
		ch   *Channel
		want float64
	}{
		{"match", &Channel{AgeGated: true}, 1},
		{"no match", &Channel{AgeGated: false}, -1},
	}
	backing := toulmin.Backing{toulmin.InSpec{Name: "age-gated", Path: []string{"channel", "AgeGated"}}}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("channel", tt.ch)
			got, _ := IsAdultChannel(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
