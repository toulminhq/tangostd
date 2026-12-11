//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgTextPtr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgTextPtr(t *testing.T) {
	if pg := ToPgTextPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := "hello"
	pg := ToPgTextPtr(&v)
	if !pg.Valid || pg.String != v {
		t.Fatalf("ToPgTextPtr: %+v", pg)
	}
}
