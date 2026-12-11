//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgTextPtr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgTextPtr(t *testing.T) {
	if FromPgTextPtr(pgtype.Text{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := "world"
	got := FromPgTextPtr(pgtype.Text{String: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgTextPtr=%v", got)
	}
}
