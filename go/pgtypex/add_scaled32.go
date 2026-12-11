//ff:func feature=pgtypex type=util control=sequence
//ff:what addScaled32 — *dst 에 n*mul 을 더한다 (int32 를 넘치면 오류, *dst 는 그대로)
package pgtypex

import (
	"errors"
	"math"
)

// addScaled32 adds n*mul to *dst, or returns an error and leaves *dst as
// it was when the sum leaves the int32 range: "P999999999Y" would otherwise
// wrap the month count to a negative interval. n and mul come from int32
// fields, so n*mul cannot overflow int64.
func addScaled32(dst *int32, n, mul int64) error {
	sum := int64(*dst) + n*mul
	if sum > math.MaxInt32 || sum < math.MinInt32 {
		return errors.New("pgtypex: ISO 8601 duration component out of range")
	}
	*dst = int32(sum)
	return nil
}
