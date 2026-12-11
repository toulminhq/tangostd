//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt2 — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgInt2(t *testing.T) {
	v := int16(42)
	pg := ToPgInt2(v)
	if !pg.Valid || pg.Int16 != v {
		t.Fatalf("ToPgInt2: %+v", pg)
	}
}
