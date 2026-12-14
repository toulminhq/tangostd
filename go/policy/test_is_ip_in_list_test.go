//ff:func feature=policy type=rule control=iteration dimension=1
//ff:what TestIsIPInList — tests IsIPInList rule
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsIPInList(t *testing.T) {
	blocklist := &IPListSpec{Purpose: "blocklist", List: []string{"1.2.3.4"}}
	whitelist := &IPListSpec{Purpose: "whitelist", List: []string{"10.0.0.1"}}
	tests := []struct {
		name string
		ip   string
		list *IPListSpec
		want float64
	}{
		{"blocked", "1.2.3.4", blocklist, 1},
		{"not blocked", "5.6.7.8", blocklist, -1},
		{"whitelisted", "10.0.0.1", whitelist, 1},
		{"not whitelisted", "5.6.7.8", whitelist, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			ctx := toulmin.NewContext()
			ctx.Set("clientIP", tt.ip)
			backing := toulmin.Backing{toulmin.InSpec{Name: "client-ip", Path: []string{"clientIP"}}, tt.list}
			got, _ := IsIPInList(ctx, backing)
			if got != tt.want {
				t.Errorf("got %v, want %v", got, tt.want)
			}
		})
	}
}
