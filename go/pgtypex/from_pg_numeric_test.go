//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgNumeric — 십진 텍스트, NaN 은 따옴표 없이, !Valid 는 빈 문자열
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgNumeric(t *testing.T) {
	if got := FromPgNumeric(pgtype.Numeric{}); got != "" {
		t.Errorf("invalid=%q", got)
	}
	if got := FromPgNumeric(pgtype.Numeric{NaN: true, Valid: true}); got != "NaN" {
		t.Errorf("NaN=%q", got)
	}
	var n pgtype.Numeric
	if err := n.Scan("-123.456"); err != nil {
		t.Fatal(err)
	}
	if got := FromPgNumeric(n); got != "-123.456" {
		t.Errorf("-123.456=%q", got)
	}
}
