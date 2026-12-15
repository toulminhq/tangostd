//ff:func feature=file type=util control=iteration dimension=1
//ff:what TestReadRecords — boundaries, source positions, CSV quoting and bad records.
package file

import (
	"context"
	"errors"
	"io"
	"strings"
	"testing"
)

func TestReadRecords(t *testing.T) {
	for _, test := range []struct {
		fmt, in    string
		header     bool
		start, end int64
		count      int
		fail       bool
	}{
		{"tsv", "a\tb\n1\t2\n3\t4\nbad", true, 2, 2, 1, false},
		{"csv", "id,text\n1,\"a\nb\"\n2,c", true, 1, 0, 2, false},
		{"csv", "a,b\n\"x,y", true, 1, 0, 0, true},
		{"tsv", "a\ta\n1\t2", true, 1, 0, 0, true},
		{"jsonl", "{}\n{", false, 1, 0, 1, true},
		{"jsonl", "{} 1", false, 1, 0, 0, true},
		{"text", "", false, 1, 0, 0, false},
		{"text", strings.Repeat("x", 8<<20) + "x", false, 1, 0, 0, true},
	} {
		count := 0
		err := readRecords(t.Context(), strings.NewReader(test.in), test.fmt, test.header, test.start, test.end, func(x any) error {
			m := x.(map[string]any)
			if m["number"] != test.start+int64(count) || (test.fmt == "csv" && count == 1 && m["line"] != int64(4)) {
				t.Fatal(m)
			}
			count++
			return nil
		})
		if count != test.count || (err != nil) != test.fail {
			t.Fatal(test.fmt, count, err)
		}
	}
	ctx, cancel := context.WithCancel(t.Context())
	err := readRecords(ctx, strings.NewReader("a\nb"), "text", false, 1, 0, func(any) error { cancel(); return nil })
	if !errors.Is(err, context.Canceled) {
		t.Fatal(err)
	}
	err = readRecords(t.Context(), strings.NewReader("a\nb"), "text", false, 1, 0, func(any) error { return io.ErrUnexpectedEOF })
	if !errors.Is(err, io.ErrUnexpectedEOF) {
		t.Fatal(err)
	}
}
