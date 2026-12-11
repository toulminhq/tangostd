//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgInt2 — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgInt2(t *testing.T) {
	if !IsNilPgInt2(pgtype.Int2{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgInt2(pgtype.Int2{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
