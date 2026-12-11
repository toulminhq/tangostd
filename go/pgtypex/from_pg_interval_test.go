//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFromPgInterval — pgtype.Interval 을 ISO 8601 문자열로 꺼낸다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFromPgInterval(t *testing.T) {
	if got := FromPgInterval(pgtype.Interval{Microseconds: 2 * 3600 * 1_000_000, Valid: true}); got != "PT2H" {
		t.Fatalf("FromPgInterval=%q", got)
	}
}
