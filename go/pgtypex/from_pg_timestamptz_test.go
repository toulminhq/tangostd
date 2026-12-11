//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgTimestamptz — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"
	"time"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgTimestamptz(t *testing.T) {
	v := time.Date(2026, 4, 30, 12, 34, 56, 0, time.UTC)
	if got := FromPgTimestamptz(pgtype.Timestamptz{Time: v, Valid: true}); got != v {
		t.Fatalf("FromPgTimestamptz=%v, want %v", got, v)
	}
}
