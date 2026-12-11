//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgTimestamptzPtr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
	"time"
)

func TestToPgTimestamptzPtr(t *testing.T) {
	if pg := ToPgTimestamptzPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := time.Date(2026, 4, 30, 12, 34, 56, 0, time.UTC)
	pg := ToPgTimestamptzPtr(&v)
	if !pg.Valid || pg.Time != v {
		t.Fatalf("ToPgTimestamptzPtr: %+v", pg)
	}
}
