//ff:func feature=diagnostic type=util control=sequence
//ff:what Sort — 진단을 위치·코드 순으로 안정 정렬한다(결정적 출력)
package diagnostic

import "slices"

// Sort orders diags in place by Compare, keeping the original order of
// equal ones, so output does not depend on map or goroutine order as long
// as each producer appends in a fixed order.
func Sort(diags []Diagnostic) {
	slices.SortStableFunc(diags, Compare)
}
