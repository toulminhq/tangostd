//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInt4 — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInt4(t *testing.T) {
	v := int32(42)
	if got := FromPgInt4(pgtype.Int4{Int32: v, Valid: true}); got != v {
		t.Fatalf("FromPgInt4=%v, want %v", got, v)
	}
}
