//ff:func feature=diagnostic type=test control=iteration dimension=1
//ff:what lineStart — 줄의 첫 바이트 오프셋, 줄이 모자라면 글 길이
package diagnostic

import "testing"

func TestLineStart(t *testing.T) {
	src := []byte("ab\n\ncd")
	cases := []struct{ line, want int }{{1, 0}, {2, 3}, {3, 4}, {4, 6}}
	for _, c := range cases {
		if got := lineStart(src, c.line); got != c.want {
			t.Errorf("lineStart(%d) = %d, want %d", c.line, got, c.want)
		}
	}
}
