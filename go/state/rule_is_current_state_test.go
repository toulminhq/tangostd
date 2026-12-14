//ff:func feature=state type=rule control=iteration dimension=1
//ff:what TestIsCurrentStateRule — IsCurrentState: 일치 +1, 불일치 -1, 입력 오류
package state

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsCurrentStateRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("from", "pending")
	ctx.Set("currentState", "pending")
	from := toulmin.InSpec{Name: "from", Path: []string{"from"}}
	current := toulmin.InSpec{Name: "current-state", Path: []string{"currentState"}}
	tests := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"match", toulmin.Backing{from, current}, 1, false},
		{"mismatch", toulmin.Backing{toulmin.InSpec{Name: "from", Value: "draft"}, current}, -1, false},
		{"from missing", toulmin.Backing{current}, -1, true},
		{"current-state missing", toulmin.Backing{from}, -1, true},
	}
	for _, tt := range tests {
		got, ev := IsCurrentState(ctx, tt.backing)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
