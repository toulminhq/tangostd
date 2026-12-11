//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgDate — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
	"time"
)

func TestToPgDate(t *testing.T) {
	v := time.Date(2026, 4, 30, 0, 0, 0, 0, time.UTC)
	pg := ToPgDate(v)
	if !pg.Valid || pg.Time != v {
		t.Fatalf("ToPgDate: %+v", pg)
	}
}
