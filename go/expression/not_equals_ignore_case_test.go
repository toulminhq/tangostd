//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNotEqualsIgnoreCase — inverse of EqualsIgnoreCase, missing value holds, witness unchanged
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNotEqualsIgnoreCase(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
	}{
		{"different case is equal", toulmin.Backing{in("value", "A@B.C"), in("target", "a@b.c")}, -1},
		{"different text", toulmin.Backing{in("value", "a@b.c"), in("target", "x@b.c")}, 1},
		{"missing value", toulmin.Backing{in("target", "a")}, 1},
	}
	for _, c := range cases {
		v, ev := NotEqualsIgnoreCase(ctx, c.backing)
		fact, isFact := ev.(toulmin.Fact)
		if v != c.want || !isFact || fact.Expected != "equals ignoring case "+c.backing[len(c.backing)-1].(toulmin.InSpec).Value.(string) {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
