//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestEqualsIgnoreCase — holds across case, fails on other text and whitespace, missing value, types and ctx path
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestEqualsIgnoreCase(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("email", "Person@Gmail.com")
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
	}{
		{"same case", toulmin.Backing{in("value", "a@b.c"), in("target", "a@b.c")}, 1},
		{"different case", toulmin.Backing{in("value", "A@B.C"), in("target", "a@b.c")}, 1},
		{"unicode fold", toulmin.Backing{in("value", "ΣΑΣ"), in("target", "σας")}, 1},
		{"different text", toulmin.Backing{in("value", "a@b.c"), in("target", "x@b.c")}, -1},
		{"whitespace not trimmed", toulmin.Backing{in("value", " a@b.c"), in("target", "a@b.c")}, -1},
		{"empty strings", toulmin.Backing{in("value", ""), in("target", "")}, 1},
		{"missing value", toulmin.Backing{in("target", "a")}, -1},
		{"nil equals nothing, not even a missing target", toulmin.Backing{in("value", nil)}, -1},
		{"type mismatch: bool vs string", toulmin.Backing{in("value", true), in("target", "TRUE")}, 1},
		{"ctx path", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"email"}}, in("target", "person@gmail.com")}, 1},
	}
	for _, c := range cases {
		v, ev := EqualsIgnoreCase(ctx, c.backing)
		fact, isFact := ev.(toulmin.Fact)
		if v != c.want || !isFact || fact.Where != "value" {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
