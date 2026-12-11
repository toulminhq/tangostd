//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInt2Ptr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInt2Ptr(t *testing.T) {
	if FromPgInt2Ptr(pgtype.Int2{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := int16(-7)
	got := FromPgInt2Ptr(pgtype.Int2{Int16: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgInt2Ptr=%v", got)
	}
}
