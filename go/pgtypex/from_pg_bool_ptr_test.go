//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgBoolPtr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgBoolPtr(t *testing.T) {
	if FromPgBoolPtr(pgtype.Bool{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := false
	got := FromPgBoolPtr(pgtype.Bool{Bool: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgBoolPtr=%v", got)
	}
}
