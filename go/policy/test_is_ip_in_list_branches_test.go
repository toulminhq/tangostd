//ff:func feature=policy type=rule control=sequence
//ff:what TestIsIPInList_Branches — covers missing list, clientIP type-assertion failure, and missing clientIP branches of IsIPInList
package policy

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsIPInList_Branches(t *testing.T) {
	ip := toulmin.InSpec{Name: "client-ip", Path: []string{"clientIP"}}
	list := &IPListSpec{Purpose: "blocklist", List: []string{"1.2.3.4"}}

	t.Run("no list", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("clientIP", "1.2.3.4")

		got, evidence := IsIPInList(ctx, toulmin.Backing{ip})
		if got != -1 {
			t.Errorf("expected -1 without a list, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected input error evidence, got %v", evidence)
		}
	})

	t.Run("clientIP wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("clientIP", 12345)

		got, _ := IsIPInList(ctx, toulmin.Backing{ip, list})
		if got != -1 {
			t.Errorf("expected -1 when clientIP is not a string, got %v", got)
		}
	})

	t.Run("clientIP unset", func(t *testing.T) {
		ctx := toulmin.NewContext()

		got, _ := IsIPInList(ctx, toulmin.Backing{ip, list})
		if got != -1 {
			t.Errorf("expected -1 when clientIP is unset, got %v", got)
		}
	})
}
