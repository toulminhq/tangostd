//ff:func feature=feature type=util control=sequence
//ff:what sameAttr — 두 속성 값이 같은 비교 가능 타입이고 같은지 (슬라이스·맵은 패닉 대신 거짓)
package feature

import "reflect"

// sameAttr reports whether a and b have the same comparable dynamic type and
// are equal. Comparing two interfaces holding a slice or map with == panics;
// an attribute that is a JSON array would otherwise crash the request. Two
// nils are equal.
func sameAttr(a, b any) bool {
	if a == nil || b == nil {
		return a == nil && b == nil
	}
	ta := reflect.TypeOf(a)
	if ta != reflect.TypeOf(b) || !ta.Comparable() {
		return false
	}
	return a == b
}
