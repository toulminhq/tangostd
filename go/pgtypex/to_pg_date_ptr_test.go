//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgDatePtr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
	"time"
)

func TestToPgDatePtr(t *testing.T) {
	if pg := ToPgDatePtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := time.Date(2026, 4, 30, 0, 0, 0, 0, time.UTC)
	pg := ToPgDatePtr(&v)
	if !pg.Valid || pg.Time != v {
		t.Fatalf("ToPgDatePtr: %+v", pg)
	}
}
