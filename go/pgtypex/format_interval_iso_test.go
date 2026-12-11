//ff:func feature=pgtypex type=util control=sequence
//ff:what TestFormatIntervalISO — 0 은 PT0S, 날짜부만·날짜+시간부를 직렬화한다
package pgtypex

import (
	"testing"

	"github.com/jackc/pgx/v5/pgtype"
)

func TestFormatIntervalISO(t *testing.T) {
	if got := formatIntervalISO(pgtype.Interval{Valid: true}); got != "PT0S" {
		t.Errorf("zero=%q", got)
	}
	if got := formatIntervalISO(pgtype.Interval{Days: 1, Valid: true}); got != "P1D" {
		t.Errorf("1 day=%q", got)
	}
	v := pgtype.Interval{Months: 14, Days: 5, Microseconds: int64(3661)*1_000_000 + 500_000, Valid: true}
	if got := formatIntervalISO(v); got != "P1Y2M5DT1H1M1.5S" {
		t.Errorf("complex=%q", got)
	}
}
