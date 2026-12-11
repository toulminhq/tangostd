//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInt8 — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInt8(t *testing.T) {
	v := int64(42)
	if got := FromPgInt8(pgtype.Int8{Int64: v, Valid: true}); got != v {
		t.Fatalf("FromPgInt8=%v, want %v", got, v)
	}
}
