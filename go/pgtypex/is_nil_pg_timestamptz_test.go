//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgTimestamptz — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgTimestamptz(t *testing.T) {
	if !IsNilPgTimestamptz(pgtype.Timestamptz{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgTimestamptz(pgtype.Timestamptz{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
