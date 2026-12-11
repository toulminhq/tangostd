//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgFloat4 — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgFloat4(t *testing.T) {
	v := float32(1.5)
	pg := ToPgFloat4(v)
	if !pg.Valid || pg.Float32 != v {
		t.Fatalf("ToPgFloat4: %+v", pg)
	}
}
