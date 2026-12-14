//ff:func feature=price type=rule control=sequence
//ff:what TestIsMemberLevel_NilUser — tests IsMemberLevel with nil user
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsMemberLevel_NilUser(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("membership", "")
	mb := &MemberSpec{Level: "basic", Discount: &DiscountSpec{}}
	in := toulmin.InSpec{Name: "membership", Path: []string{"membership"}}
	got, _ := IsMemberLevel(ctx, toulmin.Backing{in, mb})
	if got != -1 {
		t.Error("expected -1 for nil user")
	}
}
