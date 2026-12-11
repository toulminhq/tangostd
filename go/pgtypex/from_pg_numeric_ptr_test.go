//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgNumericPtr — !Valid 는 nil, Valid 는 십진 텍스트 포인터
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgNumericPtr(t *testing.T) {
	if FromPgNumericPtr(pgtype.Numeric{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	var n pgtype.Numeric
	if err := n.Scan("42.5"); err != nil {
		t.Fatal(err)
	}
	got := FromPgNumericPtr(n)
	if got == nil || *got != "42.5" {
		t.Fatalf("FromPgNumericPtr=%v", got)
	}
}
