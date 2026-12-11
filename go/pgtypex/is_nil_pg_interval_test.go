//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgInterval — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgInterval(t *testing.T) {
	if !IsNilPgInterval(pgtype.Interval{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgInterval(pgtype.Interval{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
