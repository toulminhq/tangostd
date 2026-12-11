//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestNilSpoof — nil·타입 있는 nil·"<nil>" 문자열·빈 목록이 같음·비어 있지 않음·목록 소속으로 판정되지 않는다 (정상 값은 그대로)
package expression

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestNilSpoof(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	var nilPtr *int64
	var nilMap map[string]any
	one := int64(1)
	cases := []struct {
		name  string
		rule  func(toulmin.Context, toulmin.Specs) (float64, any)
		specs toulmin.Specs
		want  float64
	}{
		{"Equals: both nil", Equals, toulmin.Specs{in("value", nil), in("target", nil)}, -1},
		{"Equals: missing owner vs missing user", Equals, toulmin.Specs{toulmin.InSpec{Name: "value", Path: []string{"owner"}}, toulmin.InSpec{Name: "target", Path: []string{"user"}}}, -1},
		{"Equals: \"<nil>\" vs nil target", Equals, toulmin.Specs{in("value", "<nil>"), in("target", nil)}, -1},
		{"Equals: \"<nil>\" vs typed nil", Equals, toulmin.Specs{in("value", "<nil>"), in("target", nilPtr)}, -1},
		{"Equals: typed nil vs typed nil", Equals, toulmin.Specs{in("value", nilPtr), in("target", nilPtr)}, -1},
		{"Equals: normal values", Equals, toulmin.Specs{in("value", int64(7)), in("target", "7")}, 1},
		{"Equals: pointer to value", Equals, toulmin.Specs{in("value", &one), in("target", &one)}, 1},
		{"EqualsIgnoreCase: \"<NIL>\" vs nil", EqualsIgnoreCase, toulmin.Specs{in("value", "<NIL>"), in("target", nil)}, -1},
		{"EqualsIgnoreCase: normal", EqualsIgnoreCase, toulmin.Specs{in("value", "A@X.test"), in("target", "a@x.TEST")}, 1},
		{"NotEquals: \"<nil>\" vs nil", NotEquals, toulmin.Specs{in("value", "<nil>"), in("target", nil)}, 1},
		{"IsNotEmpty: typed nil pointer", IsNotEmpty, toulmin.Specs{in("value", nilPtr)}, -1},
		{"IsNotEmpty: nil map", IsNotEmpty, toulmin.Specs{in("value", nilMap)}, -1},
		{"IsNotEmpty: empty slice", IsNotEmpty, toulmin.Specs{in("value", []string{})}, -1},
		{"IsNotEmpty: empty map", IsNotEmpty, toulmin.Specs{in("value", map[string]any{})}, -1},
		{"IsNotEmpty: slice with element", IsNotEmpty, toulmin.Specs{in("value", []string{"admin"})}, 1},
		{"IsNotEmpty: zero number", IsNotEmpty, toulmin.Specs{in("value", int64(0))}, 1},
		{"IsEmpty: typed nil pointer", IsEmpty, toulmin.Specs{in("value", nilPtr)}, 1},
		{"IsEmpty: empty slice", IsEmpty, toulmin.Specs{in("value", []any{})}, 1},
		{"IsIn: typed nil in \"<nil>\"", IsIn, toulmin.Specs{in("value", nilPtr), in("list", "<nil>")}, -1},
		{"IsIn: empty value in empty list", IsIn, toulmin.Specs{in("value", ""), in("list", "")}, -1},
		{"IsIn: empty value in list with empty item", IsIn, toulmin.Specs{in("value", ""), in("list", "a, ,b")}, -1},
		{"IsIn: normal member", IsIn, toulmin.Specs{in("value", "b"), in("list", "a, ,b")}, 1},
	}
	for _, c := range cases {
		if v, _ := c.rule(ctx, c.specs); v != c.want {
			t.Errorf("%s: got %v, want %v", c.name, v, c.want)
		}
	}
}
