//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgDate — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"
	"time"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgDate(t *testing.T) {
	v := time.Date(2026, 4, 30, 0, 0, 0, 0, time.UTC)
	if got := FromPgDate(pgtype.Date{Time: v, Valid: true}); got != v {
		t.Fatalf("FromPgDate=%v, want %v", got, v)
	}
}
