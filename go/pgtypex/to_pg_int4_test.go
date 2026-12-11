//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt4 — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgInt4(t *testing.T) {
	v := int32(42)
	pg := ToPgInt4(v)
	if !pg.Valid || pg.Int32 != v {
		t.Fatalf("ToPgInt4: %+v", pg)
	}
}
