//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInt4Ptr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInt4Ptr(t *testing.T) {
	if FromPgInt4Ptr(pgtype.Int4{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := int32(-7)
	got := FromPgInt4Ptr(pgtype.Int4{Int32: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgInt4Ptr=%v", got)
	}
}
