//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgTimestamptz — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
	"time"
)

func TestToPgTimestamptz(t *testing.T) {
	v := time.Date(2026, 4, 30, 12, 34, 56, 0, time.UTC)
	pg := ToPgTimestamptz(v)
	if !pg.Valid || pg.Time != v {
		t.Fatalf("ToPgTimestamptz: %+v", pg)
	}
}
