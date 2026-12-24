//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestHasKey — 맵의 키 존재와 값의 참·거짓, nil, 사용자 정의 키 타입을 구별한다
package expression

import (
	"github.com/tangine/tangine/go/pkg/tangine"
	"testing"
)

func TestHasKey(t *testing.T) {
	type alias string
	ctx := tangine.NewContext()
	backing := tangine.Backing{tangine.InSpec{Name: "value", Path: []string{"catalog"}}, tangine.InSpec{Name: "key", Path: []string{"name"}}}
	cases := []struct {
		value, key any
		want       float64
	}{
		{map[string]bool{"x": false}, "x", 1},
		{map[string]any{"": nil}, "", 1},
		{map[alias]*int{"op": nil}, "op", 1},
		{map[string]int{"op": 0}, alias("op"), 1},
		{map[string]bool{"X": true}, "x", -1},
		{map[string]bool(nil), "x", -1},
	}
	for _, tc := range cases {
		ctx.Set("catalog", tc.value)
		ctx.Set("name", tc.key)
		v, ev := HasKey(ctx, backing)
		fact, ok := ev.(tangine.Fact)
		if !ok || v != tc.want || fact.Actual != (tc.want > 0) {
			t.Errorf("%v: got %v, %#v", tc, v, ev)
		}
	}
}
