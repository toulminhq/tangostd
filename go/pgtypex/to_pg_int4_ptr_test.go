//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt4Ptr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgInt4Ptr(t *testing.T) {
	if pg := ToPgInt4Ptr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := int32(42)
	pg := ToPgInt4Ptr(&v)
	if !pg.Valid || pg.Int32 != v {
		t.Fatalf("ToPgInt4Ptr: %+v", pg)
	}
}
