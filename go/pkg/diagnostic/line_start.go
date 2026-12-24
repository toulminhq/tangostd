//ff:func feature=diagnostic type=util control=iteration dimension=1
//ff:what lineStart — 1부터 세는 줄의 첫 바이트 오프셋(줄이 모자라면 글 길이)
package diagnostic

import "bytes"

// lineStart returns the byte offset where the 1-based line starts in src,
// or len(src) when src has fewer lines.
func lineStart(src []byte, line int) int {
	off := 0
	for l := 1; l < line; l++ {
		i := bytes.IndexByte(src[off:], '\n')
		if i < 0 {
			return len(src)
		}
		off += i + 1
	}
	return off
}
