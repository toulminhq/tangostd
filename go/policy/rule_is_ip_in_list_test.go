//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsIPInListRule — IsIPInList: IPListSpec·in list 두 경로, 목록 밖, 입력 오류
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsIPInListRule(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("clientIP", "1.2.3.4")
	ctx.Set("badIP", 12345)
	ip := toulmin.InSpec{Name: "client-ip", Path: []string{"clientIP"}}
	block := &IPListSpec{Purpose: "blocklist", List: []string{"9.9.9.9", "1.2.3.4"}}
	other := &IPListSpec{Purpose: "whitelist", List: []string{"10.0.0.1"}}
	tests := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantErr bool
	}{
		{"IPListSpec in list", toulmin.Backing{ip, block}, 1, false},
		{"IPListSpec not in list", toulmin.Backing{other, ip}, -1, false},
		{"in list in list", toulmin.Backing{ip, toulmin.InSpec{Name: "list", Value: []string{"1.2.3.4"}}}, 1, false},
		{"in list empty", toulmin.Backing{ip, toulmin.InSpec{Name: "list", Value: []string{}}}, -1, false},
		{"list missing", toulmin.Backing{ip}, -1, true},
		{"client-ip missing", toulmin.Backing{block}, -1, true},
		{"client-ip wrong type", toulmin.Backing{block, toulmin.InSpec{Name: "client-ip", Path: []string{"badIP"}}}, -1, true},
	}
	for _, tt := range tests {
		got, ev := IsIPInList(ctx, tt.backing)
		_, isErr := ev.(error)
		if got != tt.want || isErr != tt.wantErr || (!tt.wantErr && ev != nil) {
			t.Errorf("%s: got (%v, %v), want %v err=%v", tt.name, got, ev, tt.want, tt.wantErr)
		}
	}
}
