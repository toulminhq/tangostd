//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt8 — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgInt8(t *testing.T) {
	v := int64(42)
	pg := ToPgInt8(v)
	if !pg.Valid || pg.Int64 != v {
		t.Fatalf("ToPgInt8: %+v", pg)
	}
}
