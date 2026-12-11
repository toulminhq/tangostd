//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgText — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgText(t *testing.T) {
	if !IsNilPgText(pgtype.Text{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgText(pgtype.Text{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
