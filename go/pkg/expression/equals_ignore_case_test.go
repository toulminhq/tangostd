//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestEqualsIgnoreCase — holds across case, fails on other text and whitespace, missing value, types and ctx path
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestEqualsIgnoreCase(t *testing.T) {
	ctx := tangine.NewContext()
	ctx.Set("email", "Person@Gmail.com")
	in := func(name string, v any) tangine.InSpec { return tangine.InSpec{Name: name, Value: v} }
	cases := []struct {
		name    string
		backing tangine.Backing
		want    float64
	}{
		{"same case", tangine.Backing{in("value", "a@b.c"), in("target", "a@b.c")}, 1},
		{"different case", tangine.Backing{in("value", "A@B.C"), in("target", "a@b.c")}, 1},
		{"unicode fold", tangine.Backing{in("value", "ΣΑΣ"), in("target", "σας")}, 1},
		{"different text", tangine.Backing{in("value", "a@b.c"), in("target", "x@b.c")}, -1},
		{"whitespace not trimmed", tangine.Backing{in("value", " a@b.c"), in("target", "a@b.c")}, -1},
		{"empty strings", tangine.Backing{in("value", ""), in("target", "")}, 1},
		{"missing value", tangine.Backing{in("target", "a")}, -1},
		{"nil equals nothing, not even a missing target", tangine.Backing{in("value", nil)}, -1},
		{"type mismatch: bool vs string", tangine.Backing{in("value", true), in("target", "TRUE")}, 1},
		{"ctx path", tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"email"}}, in("target", "person@gmail.com")}, 1},
	}
	for _, c := range cases {
		v, ev := EqualsIgnoreCase(ctx, c.backing)
		fact, isFact := ev.(tangine.Fact)
		if v != c.want || !isFact || fact.Where != "value" {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
