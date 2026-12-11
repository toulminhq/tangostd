//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInt2 — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInt2(t *testing.T) {
	v := int16(42)
	if got := FromPgInt2(pgtype.Int2{Int16: v, Valid: true}); got != v {
		t.Fatalf("FromPgInt2=%v, want %v", got, v)
	}
}
