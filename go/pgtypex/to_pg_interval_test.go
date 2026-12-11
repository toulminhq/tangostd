//ff:func feature=pgtypex type=util control=sequence
//ff:what TestToPgInterval — ISO 8601 을 Valid:true 로 감싸고 파싱 실패는 Valid:false
package pgtypex

import "testing"

func TestToPgInterval(t *testing.T) {
	pg := ToPgInterval("PT2H")
	if !pg.Valid || pg.Microseconds != 2*3600*1_000_000 {
		t.Fatalf("ToPgInterval: %+v", pg)
	}
	if pg := ToPgInterval("not-iso"); pg.Valid {
		t.Error("malformed input must produce Valid:false")
	}
}
