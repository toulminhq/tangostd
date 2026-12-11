//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInt8Ptr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInt8Ptr(t *testing.T) {
	if FromPgInt8Ptr(pgtype.Int8{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := int64(-7)
	got := FromPgInt8Ptr(pgtype.Int8{Int64: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgInt8Ptr=%v", got)
	}
}
