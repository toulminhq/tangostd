//ff:func feature=pgtypex type=util control=sequence
//ff:what interval 의 Months·Days 를 ISO 8601 duration 날짜부 "nYnMnD" 로 직렬화한다 (0 컴포넌트 생략)
package pgtypex

import "strconv"

func formatIntervalDate(totalMonths, days int32) string {
	s := ""
	years := totalMonths / 12
	months := totalMonths % 12
	if years != 0 {
		s += strconv.FormatInt(int64(years), 10) + "Y"
	}
	if months != 0 {
		s += strconv.FormatInt(int64(months), 10) + "M"
	}
	if days != 0 {
		s += strconv.FormatInt(int64(days), 10) + "D"
	}
	return s
}
