//ff:func feature=file type=util control=iteration dimension=1
//ff:what recordBytes — cap a logical record before decoding, preserving quoted CSV newlines.
package file

import (
	"bufio"
	"bytes"
	"context"
	"fmt"
	"io"
)

func recordBytes(ctx context.Context, r *bufio.Reader, format string, line *int64) ([]byte, error) {
	var buf []byte
	quotes := 0
	for {
		if err := ctx.Err(); err != nil {
			return nil, err
		}
		part, err := r.ReadSlice('\n')
		if len(buf)+len(part) > 8<<20 {
			return nil, fmt.Errorf("record exceeds 8 MiB")
		}
		if format == "csv" {
			quotes += bytes.Count(part, []byte{'"'})
		}
		if err == bufio.ErrBufferFull {
			buf = append(buf, part...)
			continue
		}
		if err != nil && err != io.EOF {
			return nil, err
		}
		if err == io.EOF && len(buf)+len(part) == 0 {
			return nil, io.EOF
		}
		*line++
		if quotes%2 == 1 && err == nil {
			buf = append(buf, part...)
			continue
		}
		if buf != nil {
			part = append(buf, part...)
		}
		return bytes.TrimSuffix(bytes.TrimSuffix(part, []byte{'\n'}), []byte{'\r'}), nil
	}
}
