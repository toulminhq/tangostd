//ff:func feature=pgtypex type=util control=sequence
//ff:what pgtype.Interval 의 (Months, Days, Microseconds) 를 ISO 8601 duration 표기로 직렬화한다
package pgtypex

import "github.com/jackc/pgx/v5/pgtype"

// formatIntervalISO renders a pgtype.Interval as ISO 8601 duration. PG's
// month/day/microsecond decomposition is preserved (months cannot be
// expressed in microseconds without a calendar context). Zero intervals
// render as "PT0S" — the standard short form for an empty duration.
func formatIntervalISO(v pgtype.Interval) string {
	if v.Months == 0 && v.Days == 0 && v.Microseconds == 0 {
		return "PT0S"
	}
	s := "P" + formatIntervalDate(v.Months, v.Days)
	if v.Microseconds != 0 {
		s += "T" + formatIntervalTime(v.Microseconds)
	}
	return s
}
