//ff:func feature=text type=util control=iteration dimension=1
//ff:what TestTruncateText — rune-safe cut with default or given suffix, short text unchanged, input errors
package text

import (
	"testing"

	"github.com/tangine/tangine/go/pkg/tangine"
)

func TestTruncateText(t *testing.T) {
	out := tangine.OutSpec{Name: "truncated", Path: []string{"t"}}
	ok := []struct {
		text   string
		max    int64
		suffix any
		want   string
	}{
		{"긴 문장입니다", 3, nil, "긴 문..."},
		{"긴 문장입니다", 3, "…", "긴 문…"},
		{"짧다", 5, nil, "짧다"},
	}
	for _, c := range ok {
		ctx := tangine.NewContext()
		s := tangine.Backing{tangine.InSpec{Name: "text", Value: c.text}, tangine.InSpec{Name: "max-length", Value: c.max}, out}
		if c.suffix != nil {
			s = append(s, tangine.InSpec{Name: "suffix", Value: c.suffix})
		}
		err := TruncateText(ctx, s)
		if got, _ := ctx.Get("t"); err != nil || got != c.want {
			t.Fatalf("%q/%d: %v %v", c.text, c.max, err, got)
		}
	}
	text := tangine.InSpec{Name: "text", Value: "abc"}
	max := tangine.InSpec{Name: "max-length", Value: int64(1)}
	bad := []tangine.Backing{
		{},
		{text},
		{text, tangine.InSpec{Name: "max-length", Value: int64(-1)}},
		{text, max, tangine.InSpec{Name: "suffix", Value: int64(1)}},
	}
	for i, s := range bad {
		if err := TruncateText(tangine.NewContext(), s); err == nil {
			t.Fatalf("case %d: want error", i)
		}
	}
}
