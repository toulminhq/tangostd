//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt2Ptr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgInt2Ptr(t *testing.T) {
	if pg := ToPgInt2Ptr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := int16(42)
	pg := ToPgInt2Ptr(&v)
	if !pg.Valid || pg.Int16 != v {
		t.Fatalf("ToPgInt2Ptr: %+v", pg)
	}
}
