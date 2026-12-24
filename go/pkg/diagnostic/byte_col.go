//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what ByteCol — 줄 안의 문자 단위 열(yaml.v3)을 바이트 단위 열로 바꾼다
package diagnostic

import "unicode/utf8"

// ByteCol converts col, a 1-based column counted in characters on the
// 1-based line of src (as yaml.v3 reports it), to a 1-based byte column.
// Columns past the end of the line count one byte each, and an unknown
// position (line or col below 1) is returned unchanged.
func ByteCol(src []byte, line, col int) int {
	if line < 1 || col < 1 {
		return col
	}
	rest := src[lineStart(src, line):]
	off, i := 0, 1
	for ; i < col && off < len(rest) && rest[off] != '\n'; i++ {
		_, size := utf8.DecodeRune(rest[off:])
		off += size
	}
	return off + col - i + 1
}
