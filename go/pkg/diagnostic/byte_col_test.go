//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what ByteCol — 문자 열을 바이트 열로(여러 바이트 문자, 둘째 줄, 줄 끝 너머, 모르는 위치)
package diagnostic_test

import (
	"testing"

	"github.com/tangine/tangstd/go/pkg/diagnostic"
)

func TestByteCol(t *testing.T) {
	src := []byte("a: {한글: 1}\nb: 2\n")
	cases := []struct {
		name            string
		src             []byte
		line, col, want int
	}{
		{"ascii prefix", src, 1, 5, 5},
		{"after two 3-byte chars", src, 1, 9, 13},
		{"second line", src, 2, 4, 4},
		{"past end of line", src, 2, 7, 7},
		{"past last line", src, 9, 3, 3},
		{"no source", nil, 4, 6, 6},
		{"unknown line", src, 0, 5, 5},
		{"unknown column", src, 1, 0, 0},
	}
	for _, c := range cases {
		if got := diagnostic.ByteCol(c.src, c.line, c.col); got != c.want {
			t.Errorf("%s: ByteCol(%d, %d) = %d, want %d", c.name, c.line, c.col, got, c.want)
		}
	}
}
