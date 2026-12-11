//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgFloat8 — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgFloat8(t *testing.T) {
	if !IsNilPgFloat8(pgtype.Float8{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgFloat8(pgtype.Float8{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
