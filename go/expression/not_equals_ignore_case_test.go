//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNotEqualsIgnoreCase — inverse of EqualsIgnoreCase, missing value holds, witness unchanged
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestNotEqualsIgnoreCase(t *testing.T) {
	ctx := tangine.NewContext()
	in := func(name string, v any) tangine.InSpec { return tangine.InSpec{Name: name, Value: v} }
	cases := []struct {
		name    string
		backing tangine.Backing
		want    float64
	}{
		{"different case is equal", tangine.Backing{in("value", "A@B.C"), in("target", "a@b.c")}, -1},
		{"different text", tangine.Backing{in("value", "a@b.c"), in("target", "x@b.c")}, 1},
		{"missing value", tangine.Backing{in("target", "a")}, 1},
	}
	for _, c := range cases {
		v, ev := NotEqualsIgnoreCase(ctx, c.backing)
		fact, isFact := ev.(tangine.Fact)
		if v != c.want || !isFact || fact.Expected != "equals ignoring case "+c.backing[len(c.backing)-1].(tangine.InSpec).Value.(string) {
			t.Errorf("%s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
	}
}
