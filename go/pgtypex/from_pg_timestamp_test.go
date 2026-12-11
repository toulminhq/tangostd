//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgTimestamp — pgtype 값을 그대로 꺼낸다
package pgtypex

import (
	"testing"
	"time"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgTimestamp(t *testing.T) {
	v := time.Date(2026, 4, 30, 12, 34, 56, 0, time.UTC)
	if got := FromPgTimestamp(pgtype.Timestamp{Time: v, Valid: true}); got != v {
		t.Fatalf("FromPgTimestamp=%v, want %v", got, v)
	}
}
