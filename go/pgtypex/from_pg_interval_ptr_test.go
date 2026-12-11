//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgIntervalPtr — !Valid 는 nil, Valid 는 ISO 8601 문자열 포인터
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgIntervalPtr(t *testing.T) {
	if FromPgIntervalPtr(pgtype.Interval{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	got := FromPgIntervalPtr(pgtype.Interval{Microseconds: 30 * 60 * 1_000_000, Valid: true})
	if got == nil || *got != "PT30M" {
		t.Fatalf("FromPgIntervalPtr=%v", got)
	}
}
