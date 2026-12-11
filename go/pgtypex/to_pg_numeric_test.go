//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgNumeric — 십진 문자열을 정밀도 보존해 감싸고 파싱 실패는 Valid:false
package pgtypex

import "testing"

func TestToPgNumeric(t *testing.T) {
	pg := ToPgNumeric("9999999999999999999999.999999")
	if !pg.Valid || FromPgNumeric(pg) != "9999999999999999999999.999999" {
		t.Fatalf("ToPgNumeric: %+v", pg)
	}
	if pg := ToPgNumeric("not-a-number"); pg.Valid {
		t.Error("malformed input must produce Valid:false")
	}
}
