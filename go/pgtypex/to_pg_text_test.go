//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgText — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgText(t *testing.T) {
	v := "hello"
	pg := ToPgText(v)
	if !pg.Valid || pg.String != v {
		t.Fatalf("ToPgText: %+v", pg)
	}
}
