//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgUUID — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"

	"github.com/oapi-codegen/runtime/types"
)

func TestToPgUUID(t *testing.T) {
	v := types.UUID{0x01, 0x02}
	pg := ToPgUUID(v)
	if !pg.Valid || pg.Bytes != v {
		t.Fatalf("ToPgUUID: %+v", pg)
	}
}
