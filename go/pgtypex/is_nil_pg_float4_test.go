//ff:func feature=pgtypex type=util control=sequence
//ff:what TestIsNilPgFloat4 — Valid:false 만 nil 로 본다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestIsNilPgFloat4(t *testing.T) {
	if !IsNilPgFloat4(pgtype.Float4{}) {
		t.Error("zero value must be nil")
	}
	if IsNilPgFloat4(pgtype.Float4{Valid: true}) {
		t.Error("Valid:true must be non-nil")
	}
}
