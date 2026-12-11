//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgUUID — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgUUID(t *testing.T) {
	if !IsNilPgUUID(pgtype.UUID{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgUUID(pgtype.UUID{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
