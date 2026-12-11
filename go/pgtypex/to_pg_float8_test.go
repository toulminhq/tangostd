//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgFloat8 — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgFloat8(t *testing.T) {
	v := float64(3.14159)
	pg := ToPgFloat8(v)
	if !pg.Valid || pg.Float64 != v {
		t.Fatalf("ToPgFloat8: %+v", pg)
	}
}
