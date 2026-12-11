//ff:func feature=approve type=rule control=iteration dimension=1
//ff:what TestIsCEOOverrideInputs — IsCEOOverride의 ceo·ceo 아님·없음·타입 오류
package approve

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestIsCEOOverrideInputs covers every branch of IsCEOOverride: "ceo" (from a
// ctx path), another role, and a missing or mistyped approver-role.
func TestIsCEOOverrideInputs(t *testing.T) {
	cases := []struct {
		name    string
		specs   toulmin.Specs
		want    float64
		wantErr bool
	}{
		{"ceo from ctx path", toulmin.Specs{toulmin.InSpec{Name: "approver-role", Path: []string{"approverRole"}}}, 1, false},
		{"not ceo", toulmin.Specs{toulmin.InSpec{Name: "approver-role", Value: "manager"}}, -1, false},
		{"missing", nil, -1, true},
		{"wrong type", toulmin.Specs{toulmin.InSpec{Name: "approver-role", Value: int64(42)}}, -1, true},
	}
	ctx := toulmin.NewContext()
	ctx.Set("approverRole", "ceo")
	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got, ev := IsCEOOverride(ctx, c.specs)
			if _, isErr := ev.(error); got != c.want || isErr != c.wantErr {
				t.Errorf("got %v, %v; want %v (wantErr %v)", got, ev, c.want, c.wantErr)
			}
		})
	}
}
