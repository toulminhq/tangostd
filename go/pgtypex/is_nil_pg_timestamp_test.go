//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgTimestamp — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgTimestamp(t *testing.T) {
	if !IsNilPgTimestamp(pgtype.Timestamp{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgTimestamp(pgtype.Timestamp{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
