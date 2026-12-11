//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgFloat4Ptr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgFloat4Ptr(t *testing.T) {
	if pg := ToPgFloat4Ptr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := float32(1.5)
	pg := ToPgFloat4Ptr(&v)
	if !pg.Valid || pg.Float32 != v {
		t.Fatalf("ToPgFloat4Ptr: %+v", pg)
	}
}
