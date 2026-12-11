//ff:func feature=pgtypex type=util control=sequence
//ff:what addScaled64 — *dst 에 n*mul(mul > 0)을 더한다 (곱이나 합이 int64 를 넘치면 오류, *dst 는 그대로)
package pgtypex

import (
	"errors"
	"math"
)

// addScaled64 adds n*mul (mul > 0) to *dst, or returns an error and leaves
// *dst as it was when the product or the sum would overflow int64:
// "PT9999999999999H" would otherwise wrap the microsecond count.
func addScaled64(dst *int64, n, mul int64) error {
	errRange := errors.New("pgtypex: ISO 8601 duration component out of range")
	if n > math.MaxInt64/mul || n < math.MinInt64/mul {
		return errRange
	}
	p := n * mul
	if (p > 0 && *dst > math.MaxInt64-p) || (p < 0 && *dst < math.MinInt64-p) {
		return errRange
	}
	*dst += p
	return nil
}
