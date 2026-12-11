//ff:func feature=pgtypex type=util control=selection
//ff:what ISO 8601 duration 컴포넌트 하나 (숫자 + 단위) 를 해당 누적 포인터에 더한다 (nil 포인터는 건너뜀, 넘침은 오류)
package pgtypex

import "errors"

func applyIntervalComponent(num string, unit byte, isTime bool, months, days *int32, us *int64) error {
	switch {
	case !isTime && unit == 'Y':
		n, err := parseSignedInt32(num)
		if err != nil {
			return err
		}
		if months != nil {
			return addScaled32(months, int64(n), 12)
		}
	case !isTime && unit == 'M':
		n, err := parseSignedInt32(num)
		if err != nil {
			return err
		}
		if months != nil {
			return addScaled32(months, int64(n), 1)
		}
	case !isTime && unit == 'D':
		n, err := parseSignedInt32(num)
		if err != nil {
			return err
		}
		if days != nil {
			return addScaled32(days, int64(n), 1)
		}
	case isTime && unit == 'H':
		n, err := parseSignedInt64(num)
		if err != nil {
			return err
		}
		if us != nil {
			return addScaled64(us, n, 3600*1_000_000)
		}
	case isTime && unit == 'M':
		n, err := parseSignedInt64(num)
		if err != nil {
			return err
		}
		if us != nil {
			return addScaled64(us, n, 60*1_000_000)
		}
	case isTime && unit == 'S':
		micros, err := parseSecondsToMicros(num)
		if err != nil {
			return err
		}
		if us != nil {
			return addScaled64(us, micros, 1)
		}
	default:
		return errors.New("pgtypex: unknown ISO 8601 duration unit '" + string(unit) + "'")
	}
	return nil
}
