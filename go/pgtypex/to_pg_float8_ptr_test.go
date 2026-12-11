//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgFloat8Ptr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgFloat8Ptr(t *testing.T) {
	if pg := ToPgFloat8Ptr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := float64(3.14159)
	pg := ToPgFloat8Ptr(&v)
	if !pg.Valid || pg.Float64 != v {
		t.Fatalf("ToPgFloat8Ptr: %+v", pg)
	}
}
