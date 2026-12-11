//ff:func feature=expression type=util control=selection
//ff:what isNil — nil 이거나 nil 인 포인터·맵·슬라이스·인터페이스·함수·채널이면 true
package expression

import "reflect"

// isNil reports whether v is nil or a typed nil (pointer, map, slice,
// interface, func or chan). fmt prints a typed nil pointer as "<nil>", so a
// "%v" comparison alone would treat it as a non-empty value.
func isNil(v any) bool {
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
