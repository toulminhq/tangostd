//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgNumericPtr — nil·파싱 실패는 Valid:false, 정상 값은 Valid:true
package pgtypex

import "testing"

func TestToPgNumericPtr(t *testing.T) {
	if pg := ToPgNumericPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	bad := "not-a-number"
	if pg := ToPgNumericPtr(&bad); pg.Valid {
		t.Error("malformed input must produce Valid:false")
	}
	v := "42.5"
	if pg := ToPgNumericPtr(&v); !pg.Valid || FromPgNumeric(pg) != "42.5" {
		t.Errorf("ToPgNumericPtr: %+v", pg)
	}
}
