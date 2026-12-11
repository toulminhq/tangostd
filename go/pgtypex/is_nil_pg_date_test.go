//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgDate — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgDate(t *testing.T) {
	if !IsNilPgDate(pgtype.Date{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgDate(pgtype.Date{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
