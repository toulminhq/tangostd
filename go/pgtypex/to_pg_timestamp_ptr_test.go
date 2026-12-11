//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgTimestampPtr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
	"time"
)

func TestToPgTimestampPtr(t *testing.T) {
	if pg := ToPgTimestampPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := time.Date(2026, 4, 30, 12, 34, 56, 0, time.UTC)
	pg := ToPgTimestampPtr(&v)
	if !pg.Valid || pg.Time != v {
		t.Fatalf("ToPgTimestampPtr: %+v", pg)
	}
}
