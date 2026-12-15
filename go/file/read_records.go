//ff:func feature=file type=engine control=iteration dimension=1
//ff:what readRecords — translate logical record boundaries to one-based positions.
package file

import (
	"bufio"
	"context"
	"fmt"
	"io"
)

func readRecords(ctx context.Context, src io.Reader, format string, header bool, start, end int64, yield func(any) error) error {
	r := bufio.NewReaderSize(src, 64<<10)
	var names []string
	var line, num int64
	if header {
		data, err := recordBytes(ctx, r, format, &line)
		if err == io.EOF {
			return ctx.Err()
		}
		if err != nil {
			return fmt.Errorf("header line 1: %w", err)
		}
		names, err = recordFields(data, format)
		if err != nil {
			return fmt.Errorf("header: %w", err)
		}
		if err = recordHeader(names); err != nil {
			return err
		}
	}
	for end == 0 || num < end {
		if err := ctx.Err(); err != nil {
			return err
		}
		first := line + 1
		data, err := recordBytes(ctx, r, format, &line)
		if err == io.EOF {
			return nil
		}
		if err != nil {
			return fmt.Errorf("line %d: %w", first, err)
		}
		num++
		if num < start {
			continue
		}
		v, err := recordValue(data, format, names)
		if err != nil {
			return fmt.Errorf("record %d line %d: %w", num, first, err)
		}
		if err := ctx.Err(); err != nil {
			return err
		}
		if err = yield(map[string]any{"number": num, "line": first, "value": v}); err != nil {
			return fmt.Errorf("record %d line %d: %w", num, first, err)
		}
	}
	return ctx.Err()
}
