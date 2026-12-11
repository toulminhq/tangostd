//ff:func feature=policy type=util control=selection
//ff:what isNilValue — nil 이거나 nil 인 포인터·맵·슬라이스·인터페이스·함수·채널이면 true (인증 사용자 판정용)
package policy

import "reflect"

// isNilValue reports whether v is nil or a typed nil (pointer, map, slice,
// interface, func or chan). A ContextFunc that stores a nil *Claims in
// RequestContext.User makes `user == nil` false, so IsAuthenticated,
// IsInRole and IsOwner use this instead.
func isNilValue(v any) bool {
	if v == nil {
		return true
	}
	rv := reflect.ValueOf(v)
	switch rv.Kind() {
	case reflect.Pointer, reflect.Map, reflect.Slice, reflect.Interface, reflect.Func, reflect.Chan:
		return rv.IsNil()
	default:
		return false
	}
}
