//ff:func feature=pgtypex type=util control=iteration dimension=1
//ff:what ISO 8601 duration 본문을 단위별로 누적 파싱한다 (date / time half 분리)
package pgtypex

import "errors"

// scanIntervalComponents walks a half (date or time) of an ISO 8601
// duration body, dispatching each numeric+unit pair to the matching
// accumulator pointer. Unknown units / malformed numbers return an error
// caught by parseIntervalISO.
func scanIntervalComponents(s string, isTime bool, months, days *int32, us *int64) error {
	i := 0
	for i < len(s) {
		j := i
		if s[j] == '-' || s[j] == '+' {
			j++
		}
		for j < len(s) && (s[j] >= '0' && s[j] <= '9' || s[j] == '.') {
			j++
		}
		if j == i || j >= len(s) {
			return errors.New("pgtypex: malformed ISO 8601 duration component")
		}
		if err := applyIntervalComponent(s[i:j], s[j], isTime, months, days, us); err != nil {
			return err
		}
		i = j + 1
	}
	return nil
}
