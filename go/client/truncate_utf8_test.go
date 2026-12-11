//ff:func feature=client type=util control=sequence
//ff:what TestTruncateUTF8 — 짧으면 그대로, 길면 max 바이트 이하로 UTF-8 경계에서 자른다
package client

import (
	"strings"
	"testing"
)

func TestTruncateUTF8(t *testing.T) {
	if truncateUTF8("abc", 5) != "abc" || truncateUTF8("abcdef", 3) != "abc" {
		t.Fatal("ascii truncation")
	}
	long := strings.Repeat("가", 300) // 900 bytes, 3 per rune
	got := truncateUTF8(long, 512)
	if len(got) != 510 || !strings.HasPrefix(long, got) {
		t.Fatalf("got %d bytes", len(got))
	}
}
