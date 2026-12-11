//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgBoolPtr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgBoolPtr(t *testing.T) {
	if pg := ToPgBoolPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := true
	pg := ToPgBoolPtr(&v)
	if !pg.Valid || pg.Bool != v {
		t.Fatalf("ToPgBoolPtr: %+v", pg)
	}
}
