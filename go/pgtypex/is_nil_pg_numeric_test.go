//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgNumeric — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgNumeric(t *testing.T) {
	if !IsNilPgNumeric(pgtype.Numeric{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgNumeric(pgtype.Numeric{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
