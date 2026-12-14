//ff:func feature=moderate type=rule control=iteration dimension=1
//ff:what TestIsTrustedUser — tests IsTrustedUser reading the author's score through an InSpec ctx path, criterion as TrustScoreSpec
package moderate

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsTrustedUser(t *testing.T) {
	tests := []struct {
		name  string
		score float64
		min   float64
		want  float64
	}{
		{"trusted", 0.95, 0.9, 1},
		{"not trusted", 0.5, 0.9, -1},
		{"equal", 0.9, 0.9, 1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("author", &Author{TrustScore: tt.score})
			backing := toulmin.Backing{toulmin.InSpec{Name: "trust-score", Path: []string{"author", "TrustScore"}}, &TrustScoreSpec{MinScore: tt.min}}
			got, _ := IsTrustedUser(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
