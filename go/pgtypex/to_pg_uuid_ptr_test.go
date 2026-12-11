//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgUUIDPtr — nil 은 Valid:false, 값은 Valid:true 로 감싼다
package pgtypex

import (
	"testing"

	"github.com/oapi-codegen/runtime/types"
)

func TestToPgUUIDPtr(t *testing.T) {
	if pg := ToPgUUIDPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	v := types.UUID{0x01, 0x02}
	pg := ToPgUUIDPtr(&v)
	if !pg.Valid || pg.Bytes != v {
		t.Fatalf("ToPgUUIDPtr: %+v", pg)
	}
}
