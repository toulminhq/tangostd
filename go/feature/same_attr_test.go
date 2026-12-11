//ff:func feature=feature type=util control=iteration dimension=1
//ff:what TestSameAttr — 슬라이스·맵 속성은 패닉 없이 -1, 없는 키는 nil 기준값과도 -1, 같은 스칼라는 +1
package feature

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestSameAttr(t *testing.T) {
	ctx := toulmin.NewContext()
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	attrs := map[string]any{"tags": []any{"a"}, "meta": map[string]any{}, "plan": "pro", "nothing": nil}
	cases := []struct {
		name  string
		specs toulmin.Specs
		want  float64
	}{
		{"slice attribute vs slice", toulmin.Specs{in("attributes", attrs), in("key", "tags"), in("value", []any{"a"})}, -1},
		{"map attribute vs map", toulmin.Specs{in("attributes", attrs), in("key", "meta"), in("value", map[string]any{})}, -1},
		{"missing key vs nil", toulmin.Specs{in("attributes", attrs), in("key", "absent"), in("value", nil)}, -1},
		{"present nil vs nil", toulmin.Specs{in("attributes", attrs), in("key", "nothing"), in("value", nil)}, 1},
		{"present nil vs string", toulmin.Specs{in("attributes", attrs), in("key", "nothing"), in("value", "x")}, -1},
		{"different type", toulmin.Specs{in("attributes", attrs), in("key", "plan"), in("value", 1)}, -1},
		{"same string", toulmin.Specs{in("attributes", attrs), in("key", "plan"), in("value", "pro")}, 1},
	}
	for _, c := range cases {
		if v, _ := HasAttribute(ctx, c.specs); v != c.want {
			t.Errorf("%s: got %v, want %v", c.name, v, c.want)
		}
	}
}
