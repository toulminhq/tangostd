//ff:func feature=expression type=util control=sequence
//ff:what numbers — 양쪽 "%v" 꼴을 유한한 float64 로 읽는다 (안 읽히거나 NaN·무한이면 false)
package expression

import (
	"fmt"
	"math"
	"strconv"
)

// numbers parses lhs and rhs from their "%v" form as float64. It reports
// false when either side does not parse or is NaN or ±Inf: strconv accepts
// "NaN" and "Inf", and every order comparison with NaN is false, so a
// negated order ("is not greater than") would otherwise pass on it.
func numbers(lhs, rhs any) (float64, float64, bool) {
	fv, ferr := strconv.ParseFloat(fmt.Sprintf("%v", lhs), 64)
	tv, terr := strconv.ParseFloat(fmt.Sprintf("%v", rhs), 64)
	if ferr != nil || terr != nil || math.IsNaN(fv) || math.IsNaN(tv) || math.IsInf(fv, 0) || math.IsInf(tv, 0) {
		return 0, 0, false
	}
	return fv, tv, true
}
