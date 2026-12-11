//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgTimestampPtr — !Valid 는 nil, Valid 는 값 포인터를 돌려준다
package pgtypex

import (
	"testing"
	"time"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgTimestampPtr(t *testing.T) {
	if FromPgTimestampPtr(pgtype.Timestamp{}) != nil {
		t.Fatal("invalid must produce nil")
	}
	v := time.Date(2025, 1, 2, 3, 4, 5, 0, time.UTC)
	got := FromPgTimestampPtr(pgtype.Timestamp{Time: v, Valid: true})
	if got == nil || *got != v {
		t.Fatalf("FromPgTimestampPtr=%v", got)
	}
}
