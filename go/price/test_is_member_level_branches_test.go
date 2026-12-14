//ff:func feature=price type=rule control=sequence
//ff:what TestIsMemberLevel_Branches — covers missing level and membership type-assertion failure branches of IsMemberLevel
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsMemberLevel_Branches(t *testing.T) {
	membership := toulmin.InSpec{Name: "membership", Path: []string{"membership"}}

	t.Run("no member spec or level input", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("membership", "basic")

		got, evidence := IsMemberLevel(ctx, toulmin.Backing{membership})
		if got != -1 {
			t.Errorf("expected -1 without a level, got %v", got)
		}
		if _, ok := evidence.(error); !ok {
			t.Errorf("expected error evidence, got %v", evidence)
		}
	})

	t.Run("membership wrong type", func(t *testing.T) {
		ctx := toulmin.NewContext()
		ctx.Set("membership", 123)

		mb := &MemberSpec{Level: "basic", Discount: &DiscountSpec{}}
		got, _ := IsMemberLevel(ctx, toulmin.Backing{membership, mb})
		if got != -1 {
			t.Errorf("expected -1 when membership is not a string, got %v", got)
		}
	})

	t.Run("membership unset", func(t *testing.T) {
		ctx := toulmin.NewContext()

		mb := &MemberSpec{Level: "basic", Discount: &DiscountSpec{}}
		got, _ := IsMemberLevel(ctx, toulmin.Backing{membership, mb})
		if got != -1 {
			t.Errorf("expected -1 when membership is unset, got %v", got)
		}
	})
}
