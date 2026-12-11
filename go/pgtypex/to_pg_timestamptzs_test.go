//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgTimestamptzs — 슬라이스를 원소별로 감싸고 nil 은 nil 로 둔다
package pgtypex

import (
	"testing"
	"time"
)

func TestToPgTimestamptzs(t *testing.T) {
	src := []time.Time{time.Date(2026, 4, 30, 12, 34, 56, 0, time.UTC), time.Date(2025, 1, 2, 3, 4, 5, 0, time.UTC)}
	out := ToPgTimestamptzs(src)
	if len(out) != 2 || !out[0].Valid || !out[1].Valid || out[0].Time != src[0] || out[1].Time != src[1] {
		t.Fatalf("ToPgTimestamptzs: %+v", out)
	}
	if ToPgTimestamptzs(nil) != nil {
		t.Error("nil input must produce nil output")
	}
}
