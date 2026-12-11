//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInt8Ptr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgInt8Ptr(t *testing.T) {
	if pg := ToPgInt8Ptr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := int64(42)
	pg := ToPgInt8Ptr(&v)
	if !pg.Valid || pg.Int64 != v {
		t.Fatalf("ToPgInt8Ptr: %+v", pg)
	}
}
