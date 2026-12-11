//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgFloat8 — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgFloat8(t *testing.T) {
	v := float64(3.14159)
	if got := FromPgFloat8(pgtype.Float8{Float64: v, Valid: true}); got != v {
		t.Fatalf("FromPgFloat8=%v, want %v", got, v)
	}
}
