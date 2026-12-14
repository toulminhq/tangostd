//ff:func feature=price type=rule control=iteration dimension=1
//ff:what TestIsMemberLevelInputs — IsMemberLevel의 입력 오류·MemberSpec 경로·level/discount 입력 경로
package price

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsMemberLevelInputs covers every branch of IsMemberLevel: a missing
// membership, the level and discount from a typed *MemberSpec (match,
// mismatch, empty membership), from the level and optional discount inputs
// (match with and without discount, missing level, mistyped discount).
func TestIsMemberLevelInputs(t *testing.T) {
	db := &DiscountSpec{Name: "gold", Rate: 0.1}
	gold := toulmin.InSpec{Name: "membership", Path: []string{"membership"}}
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
		wantEv  any
		wantErr bool
	}{
		{"missing membership", toulmin.Backing{&MemberSpec{Level: "gold", Discount: db}}, -1, nil, true},
		{"spec match", toulmin.Backing{gold, &MemberSpec{Level: "gold", Discount: db}}, 1, db, false},
		{"spec mismatch", toulmin.Backing{gold, &MemberSpec{Level: "vip", Discount: db}}, -1, nil, false},
		{"empty membership", toulmin.Backing{toulmin.InSpec{Name: "membership", Value: ""}, toulmin.InSpec{Name: "level", Value: ""}}, -1, nil, false},
		{"level input with discount", toulmin.Backing{gold, toulmin.InSpec{Name: "level", Value: "gold"}, toulmin.InSpec{Name: "discount", Value: db}}, 1, db, false},
		{"level input without discount", toulmin.Backing{gold, toulmin.InSpec{Name: "level", Value: "gold"}}, 1, (*DiscountSpec)(nil), false},
		{"level input missing", toulmin.Backing{gold}, -1, nil, true},
		{"discount wrong type", toulmin.Backing{gold, toulmin.InSpec{Name: "level", Value: "gold"}, toulmin.InSpec{Name: "discount", Value: "gold"}}, -1, nil, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("membership", "gold")
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsMemberLevel(ctx, c.backing)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr || (!isErr && ev != c.wantEv) {
				t.Errorf("got %v, %v; want %v, %v (wantErr %v)", got, ev, c.want, c.wantEv, c.wantErr)
			}
		})
	}
}
