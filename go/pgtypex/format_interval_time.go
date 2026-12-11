//ff:func feature=pgtypex type=util control=sequence
//ff:what interval 의 Microseconds 를 ISO 8601 duration 시간부 "nHnMn.nS" 로 직렬화한다 (음수는 컴포넌트마다 '-')
package pgtypex

import "strconv"

func formatIntervalTime(us int64) string {
	sign := ""
	if us < 0 {
		sign = "-"
		us = -us
	}
	const usPerHour = int64(3600) * 1_000_000
	const usPerMin = int64(60) * 1_000_000
	hours := us / usPerHour
	us -= hours * usPerHour
	minutes := us / usPerMin
	us -= minutes * usPerMin
	seconds := us / 1_000_000
	fracUs := us - seconds*1_000_000
	s := ""
	if hours != 0 {
		s += sign + strconv.FormatInt(hours, 10) + "H"
	}
	if minutes != 0 {
		s += sign + strconv.FormatInt(minutes, 10) + "M"
	}
	if seconds != 0 || fracUs != 0 || (hours == 0 && minutes == 0) {
		s += sign + strconv.FormatInt(seconds, 10)
		if fracUs != 0 {
			s += formatIntervalFrac(fracUs)
		}
		s += "S"
	}
	return s
}
