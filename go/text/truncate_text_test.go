//ff:func feature=text type=util control=iteration dimension=1
//ff:what TestTruncateText — rune-safe cut with default or given suffix, short text unchanged, input errors
package text

import (
	"testing"

	"github.com/toulminhq/toulmin/go/pkg/toulmin"
)

func TestTruncateText(t *testing.T) {
	out := toulmin.OutSpec{Name: "truncated", Path: []string{"t"}}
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
		ctx := toulmin.NewContext()
		s := toulmin.Backing{toulmin.InSpec{Name: "text", Value: c.text}, toulmin.InSpec{Name: "max-length", Value: c.max}, out}
		if c.suffix != nil {
			s = append(s, toulmin.InSpec{Name: "suffix", Value: c.suffix})
		}
		err := TruncateText(ctx, s)
		if got, _ := ctx.Get("t"); err != nil || got != c.want {
			t.Fatalf("%q/%d: %v %v", c.text, c.max, err, got)
		}
	}
	text := toulmin.InSpec{Name: "text", Value: "abc"}
	max := toulmin.InSpec{Name: "max-length", Value: int64(1)}
	bad := []toulmin.Backing{
		{},
		{text},
		{text, toulmin.InSpec{Name: "max-length", Value: int64(-1)}},
		{text, max, toulmin.InSpec{Name: "suffix", Value: int64(1)}},
	}
	for i, s := range bad {
		if err := TruncateText(toulmin.NewContext(), s); err == nil {
			t.Fatalf("case %d: want error", i)
		}
	}
}
