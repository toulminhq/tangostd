//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestHasDuplicates — 선언 순서에서 먼저 반복된 이름과 대소문자·공백·빈 문자열 경계를 확인한다
package expression

import (
	"github.com/tangine/tangine/go/pkg/tangine"
	"testing"
)

func TestHasDuplicates(t *testing.T) {
	type name string
	ctx := tangine.NewContext()
	ctx.Set("ref", "abc")
	cases := []struct {
		list      any
		want      float64
		duplicate any
	}{
		{[]string(nil), -1, nil},
		{[]string{"hello", "Hello", "hello "}, -1, nil},
		{[]name{"a", "b", "b", "a"}, 1, "b"},
		{[2]string{"", ""}, 1, ""},
		{[]any{"abc", tangine.CtxRef{Path: []string{"ref"}}}, 1, "abc"},
	}
	for _, tc := range cases {
		v, ev := HasDuplicates(ctx, tangine.Backing{tangine.InSpec{Name: "list", Value: tc.list}})
		want := tangine.Fact{Where: "list", Expected: "duplicate string", Actual: tc.duplicate}
		if v != tc.want || ev != want {
			t.Errorf("%v: got %v, %#v", tc, v, ev)
		}
	}
}
