//ff:func feature=moderate type=rule control=iteration dimension=1
//ff:what TestIsNewsContext — tests IsNewsContext reading the channel through an InSpec ctx path
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsNewsContext(t *testing.T) {
	tests := []struct {
		name string
		ch   *Channel
		want float64
	}{
		{"match", &Channel{Type: "news"}, 1},
		{"no match", &Channel{Type: "general"}, -1},
	}
	backing := toulmin.Backing{toulmin.InSpec{Name: "channel-type", Path: []string{"channel", "Type"}}}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("channel", tt.ch)
			got, _ := IsNewsContext(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
