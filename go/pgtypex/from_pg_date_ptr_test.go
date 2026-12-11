//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgDatePtr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"
	"time"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgDatePtr(t *testing.T) {
	if FromPgDatePtr(pgtype.Date{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := time.Date(2025, 1, 2, 0, 0, 0, 0, time.UTC)
	got := FromPgDatePtr(pgtype.Date{Time: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgDatePtr=%v", got)
	}
}
