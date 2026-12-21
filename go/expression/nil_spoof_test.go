//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNilSpoof — nil·타입 있는 nil·"<nil>" 문자열·빈 목록이 같음·비어 있지 않음·목록 소속으로 판정되지 않는다 (정상 값은 그대로)
package expression

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestNilSpoof(t *testing.T) {
	ctx := tangine.NewContext()
	in := func(name string, v any) tangine.InSpec { return tangine.InSpec{Name: name, Value: v} }
	var nilPtr *int64
	var nilMap map[string]any
	one := int64(1)
	cases := []struct {
		name    string
		rule    func(tangine.Context, tangine.Backing) (float64, any)
		backing tangine.Backing
		want    float64
	}{
		{"Equals: both nil", Equals, tangine.Backing{in("value", nil), in("target", nil)}, -1},
		{"Equals: missing owner vs missing user", Equals, tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"owner"}}, tangine.InSpec{Name: "target", Path: []string{"user"}}}, -1},
		{"Equals: \"<nil>\" vs nil target", Equals, tangine.Backing{in("value", "<nil>"), in("target", nil)}, -1},
		{"Equals: \"<nil>\" vs typed nil", Equals, tangine.Backing{in("value", "<nil>"), in("target", nilPtr)}, -1},
		{"Equals: typed nil vs typed nil", Equals, tangine.Backing{in("value", nilPtr), in("target", nilPtr)}, -1},
		{"Equals: normal values", Equals, tangine.Backing{in("value", int64(7)), in("target", "7")}, 1},
		{"Equals: pointer to value", Equals, tangine.Backing{in("value", &one), in("target", &one)}, 1},
		{"EqualsIgnoreCase: \"<NIL>\" vs nil", EqualsIgnoreCase, tangine.Backing{in("value", "<NIL>"), in("target", nil)}, -1},
		{"EqualsIgnoreCase: normal", EqualsIgnoreCase, tangine.Backing{in("value", "A@X.test"), in("target", "a@x.TEST")}, 1},
		{"NotEquals: \"<nil>\" vs nil", NotEquals, tangine.Backing{in("value", "<nil>"), in("target", nil)}, 1},
		{"IsNotEmpty: typed nil pointer", IsNotEmpty, tangine.Backing{in("value", nilPtr)}, -1},
		{"IsNotEmpty: nil map", IsNotEmpty, tangine.Backing{in("value", nilMap)}, -1},
		{"IsNotEmpty: empty slice", IsNotEmpty, tangine.Backing{in("value", []string{})}, -1},
		{"IsNotEmpty: empty map", IsNotEmpty, tangine.Backing{in("value", map[string]any{})}, -1},
		{"IsNotEmpty: slice with element", IsNotEmpty, tangine.Backing{in("value", []string{"admin"})}, 1},
		{"IsNotEmpty: zero number", IsNotEmpty, tangine.Backing{in("value", int64(0))}, 1},
		{"IsEmpty: typed nil pointer", IsEmpty, tangine.Backing{in("value", nilPtr)}, 1},
		{"IsEmpty: empty slice", IsEmpty, tangine.Backing{in("value", []any{})}, 1},
		{"IsIn: typed nil in \"<nil>\"", IsIn, tangine.Backing{in("value", nilPtr), in("list", "<nil>")}, -1},
		{"IsIn: empty value in empty list", IsIn, tangine.Backing{in("value", ""), in("list", "")}, -1},
		{"IsIn: empty value in list with empty item", IsIn, tangine.Backing{in("value", ""), in("list", "a, ,b")}, -1},
		{"IsIn: normal member", IsIn, tangine.Backing{in("value", "b"), in("list", "a, ,b")}, 1},
	}
	for _, c := range cases {
		if v, _ := c.rule(ctx, c.backing); v != c.want {
			t.Errorf("%s: got %v, want %v", c.name, v, c.want)
		}
	}
}
