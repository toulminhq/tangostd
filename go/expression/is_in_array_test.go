//ff:func feature=expression type=util control=iteration dimension=1
//ff:what TestIsInArray — IsIn·IsNotIn 의 배열 list: []any 는 Equals 규칙, []string 은 exact, 빈 배열·없는 값·쉼표 미분할
package expression

import (
	"encoding/json"
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestIsInArray(t *testing.T) {
	ctx := toulmin.NewContext()
	ctx.Set("grade", "GOLD")
	ctx.Set("allowed", []any{"VIP", "GOLD"})
	in := func(name string, v any) toulmin.InSpec { return toulmin.InSpec{Name: name, Value: v} }
	cases := []struct {
		name    string
		backing toulmin.Backing
		want    float64
	}{
		{"[]any holds", toulmin.Backing{in("value", "GOLD"), in("list", []any{"VIP", "GOLD"})}, 1},
		{"[]any fails", toulmin.Backing{in("value", "SILVER"), in("list", []any{"VIP", "GOLD"})}, -1},
		{"[]any int64 in string elements", toulmin.Backing{in("value", int64(2)), in("list", []any{"1", "2"})}, 1},
		{"[]any string in int64 elements", toulmin.Backing{in("value", "2"), in("list", []any{int64(1), int64(2)})}, 1},
		{"[]any json.Number in int64 elements", toulmin.Backing{in("value", json.Number("2")), in("list", []any{int64(2)})}, 1},
		{"[]any other number", toulmin.Backing{in("value", int64(3)), in("list", []any{int64(1), "2"})}, -1},
		{"[]any element not trimmed", toulmin.Backing{in("value", "GOLD"), in("list", []any{" GOLD"})}, -1},
		{"[]any element not split", toulmin.Backing{in("value", "a"), in("list", []any{"a,b"})}, -1},
		{"[]any comma element exact", toulmin.Backing{in("value", "a,b"), in("list", []any{"a,b"})}, 1},
		{"[]any case sensitive", toulmin.Backing{in("value", "gold"), in("list", []any{"GOLD"})}, -1},
		{"[]any bool element", toulmin.Backing{in("value", true), in("list", []any{"true"})}, 1},
		{"[]any empty", toulmin.Backing{in("value", "GOLD"), in("list", []any{})}, -1},
		{"[]any nil", toulmin.Backing{in("value", "GOLD"), in("list", []any(nil))}, -1},
		{"[]any missing value", toulmin.Backing{in("list", []any{"GOLD"})}, -1},
		{"[]any nil value is never a member, not even of nil", toulmin.Backing{in("value", nil), in("list", []any{nil})}, -1},
		{"[]any nil value vs strings", toulmin.Backing{in("value", nil), in("list", []any{"", "GOLD"})}, -1},
		{"[]string holds", toulmin.Backing{in("value", "GOLD"), in("list", []string{"VIP", "GOLD"})}, 1},
		{"[]string int64 value", toulmin.Backing{in("value", int64(2)), in("list", []string{"1", "2"})}, 1},
		{"[]string fails", toulmin.Backing{in("value", "SILVER"), in("list", []string{"VIP", "GOLD"})}, -1},
		{"[]string not trimmed", toulmin.Backing{in("value", "GOLD"), in("list", []string{" GOLD"})}, -1},
		{"[]string empty", toulmin.Backing{in("value", ""), in("list", []string{})}, -1},
		{"ctx path value, ctx ref array", toulmin.Backing{toulmin.InSpec{Name: "value", Path: []string{"grade"}}, in("list", toulmin.CtxRef{Path: []string{"allowed"}})}, 1},
		{"comma string still works", toulmin.Backing{in("value", "GOLD"), in("list", "VIP, GOLD")}, 1},
	}
	for _, c := range cases {
		v, ev := IsIn(ctx, c.backing)
		if _, isFact := ev.(toulmin.Fact); v != c.want || !isFact {
			t.Errorf("IsIn %s: got %v, %v; want %v", c.name, v, ev, c.want)
		}
		v, ev = IsNotIn(ctx, c.backing)
		if _, isFact := ev.(toulmin.Fact); v != -c.want || !isFact {
			t.Errorf("IsNotIn %s: got %v, %v; want %v", c.name, v, ev, -c.want)
		}
	}
}
