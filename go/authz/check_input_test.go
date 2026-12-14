//ff:func feature=authz type=util control=iteration dimension=1
//ff:what TestCheckInput — 필수 항목 누락과 입력 타입 오류 확인
package authz

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestCheckInput covers missing and mistyped inputs.
func TestCheckInput(t *testing.T) {
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	base := toulmin.Backing{in("action", "Read"), in("resource", "gig")}
	errCases := []struct {
		name    string
		backing toulmin.Backing
	}{
		{"missing action", toulmin.Backing{}},
		{"missing resource", toulmin.Backing{in("action", "Read")}},
		{"mistyped resource-id", append(append(toulmin.Backing{}, base...), in("resource-id", int64(9)))},
		{"mistyped owners", append(append(toulmin.Backing{}, base...), in("owners", map[string]any{}))},
	}
	for _, c := range errCases {
		t.Run(c.name, func(t *testing.T) {
			err := checkInput(toulmin.NewContext(), c.backing)
			if err == nil {
				t.Fatal("expected input error")
			}
		})
	}

	if err := checkInput(toulmin.NewContext(), base); err != nil {
		t.Fatal(err)
	}
}
