//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgFloat8Ptr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgFloat8Ptr(t *testing.T) {
	if FromPgFloat8Ptr(pgtype.Float8{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := float64(-0.5)
	got := FromPgFloat8Ptr(pgtype.Float8{Float64: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgFloat8Ptr=%v", got)
	}
}
