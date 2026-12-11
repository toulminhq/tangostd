//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgIntervalPtr — nil·파싱 실패는 Valid:false, 정상 값은 Valid:true
package pgtypex

import "testing"

func TestToPgIntervalPtr(t *testing.T) {
	if pg := ToPgIntervalPtr(nil); pg.Valid {
		t.Fatal("nil must produce Valid:false")
	}
	bad := "not-iso"
	if pg := ToPgIntervalPtr(&bad); pg.Valid {
		t.Error("malformed input must produce Valid:false")
	}
	v := "PT30M"
	if pg := ToPgIntervalPtr(&v); !pg.Valid || pg.Microseconds != 30*60*1_000_000 {
		t.Errorf("ToPgIntervalPtr: %+v", pg)
	}
}
