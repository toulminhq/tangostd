//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgInt4 — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgInt4(t *testing.T) {
	if !IsNilPgInt4(pgtype.Int4{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgInt4(pgtype.Int4{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
