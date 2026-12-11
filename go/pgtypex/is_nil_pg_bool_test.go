//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgBool — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgBool(t *testing.T) {
	if !IsNilPgBool(pgtype.Bool{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgBool(pgtype.Bool{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
