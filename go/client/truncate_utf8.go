//ff:func feature=client type=util control=iteration dimension=1
//ff:what truncateUTF8 — 문자열을 max 바이트 이하로 UTF-8 경계에서 자른다
package client

import "unicode/utf8"

// truncateUTF8 cuts s to at most max bytes without splitting a UTF-8
// sequence.
func truncateUTF8(s string, max int) string {
	if len(s) <= max {
		return s
	}
	s = s[:max]
	for len(s) > 0 && !utf8.ValidString(s) {
		s = s[:len(s)-1]
	}
	return s
}
