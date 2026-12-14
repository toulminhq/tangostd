//ff:func feature=feature type=rule control=iteration dimension=1
//ff:what TestIsRegion — tests IsRegion reading the user's region through an InSpec ctx path, criterion as RegionSpec
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsRegion(t *testing.T) {
	tests := []struct {
		name   string
		region string
		back   string
		want   float64
	}{
		{"match", "KR", "KR", 1},
		{"mismatch", "US", "KR", -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("region", tt.region)
			backing := toulmin.Backing{toulmin.InSpec{Name: "user-region", Path: []string{"region"}}, &RegionSpec{Region: tt.back}}
			got, _ := IsRegion(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
