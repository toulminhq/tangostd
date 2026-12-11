//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgBool — Valid:true 로 값을 감싼다
package pgtypex

import (
	"testing"
)

func TestToPgBool(t *testing.T) {
	v := true
	pg := ToPgBool(v)
	if !pg.Valid || pg.Bool != v {
		t.Fatalf("ToPgBool: %+v", pg)
	}
}
