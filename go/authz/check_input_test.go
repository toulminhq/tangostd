//ff:func feature=authz type=util control=iteration dimension=1
//ff:what TestCheckInput — 입력을 OPA input 문서와 data.owners로 읽고, nil claim·owners는 빈 맵, 빠지거나 타입이 틀린 입력은 오류
package authz

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

// TestCheckInput covers every branch of checkInput: each input's error
// path, the nil owners and claim defaults, and passed-through values.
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
			input, owners, err := checkInput(toulmin.NewContext(), c.backing)
			if err == nil || input != nil || owners != nil {
				t.Fatalf("got (%v, %v, %v), want an error", input, owners, err)
			}
		})
	}

	t.Run("defaults", func(t *testing.T) {
		input, owners, err := checkInput(toulmin.NewContext(), base)
		if err != nil {
			t.Fatal(err)
		}
		if owners == nil || len(owners) != 0 {
			t.Errorf("owners = %v, want an empty map", owners)
		}
		claims, ok := input["claims"].(map[string]any)
		if !ok || len(claims) != 0 {
			t.Errorf("claims = %#v, want an empty map", input["claims"])
		}
		if input["action"] != "Read" || input["resource"] != "gig" || input["resource_id"] != "" {
			t.Errorf("input = %v", input)
		}
	})

	t.Run("values", func(t *testing.T) {
		claim := map[string]any{"user_id": int64(42)}
		lookup := map[string]map[string]any{"gig": {"9": int64(42)}}
		backing := append(append(toulmin.Backing{}, base...), in("resource-id", "9"), in("claim", claim), in("owners", lookup))
		input, owners, err := checkInput(toulmin.NewContext(), backing)
		if err != nil {
			t.Fatal(err)
		}
		if owners["gig"]["9"] != int64(42) {
			t.Errorf("owners = %v", owners)
		}
		if got := input["claims"].(map[string]any); got["user_id"] != int64(42) {
			t.Errorf("claims = %v", got)
		}
		if input["resource_id"] != "9" {
			t.Errorf("resource_id = %v", input["resource_id"])
		}
	})
}
