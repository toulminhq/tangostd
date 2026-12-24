//ff:func feature=expression type=rule control=iteration dimension=1
//ff:what TestMatchesPattern — matching, nonmatching and malformed criteria
package expression

import (
	"github.com/tangine/tangine/go/pkg/tangine"
	"testing"
)

func TestMatchesPattern(t *testing.T) {
	ctx := tangine.NewContext()
	ctx.Set("text", "ab")
	for _, tc := range []struct {
		pattern string
		verdict float64
		invalid bool
	}{{"^a", 1, false}, {"z", -1, false}, {"[", -1, true}} {
		v, e := MatchesPattern(ctx, tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"text"}}, tangine.InSpec{Name: "pattern", Value: tc.pattern}})
		_, bad := e.(error)
		if v != tc.verdict || bad != tc.invalid {
			t.Fatal(tc, v, e)
		}
	}
}
